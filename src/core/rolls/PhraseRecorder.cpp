// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/rolls/PhraseRecorder.h"
#include <algorithm>
#include <cmath>
#include <utility>
#include "core/sequencer/Quantizer.h"
#include "core/engine/Engine.h"
#include "core/tuning/MusicalScales.h"
#include "core/rolls/PhraseLine.h"

namespace instrument
{
	void PhraseRecorder::arm(bool on)
	{
		// The queue belongs to the reader here: what a former take left is forgotten.
		PhraseTouch left;
		while (pull(left))
		{
		}
		++revision;
		taking.store(on, std::memory_order_release);
	}

	void PhraseRecorder::rewrite(int mode, bool grid)
	{
		useGrid.store(grid);
		if (rewriteMode.exchange(mode) != mode)
			++revision;
	}

	bool PhraseRecorder::rewriting(int track) const
	{
		return armed() && rewriteMode.load() >= 0 && (listening.load() & (1u << track)) != 0;
	}

	bool PhraseRecorder::sweepStep(PatternId id, int step, double song, const SequencerGrid &grid)
	{
		if (!rewriting(id.track))
			return false;
		auto &turns = tracks[static_cast<std::size_t>(id.track)].turns;
		turns.mode = static_cast<RewriteMode>(rewriteMode.load());
		turns.prepare(revision.load(), id.index(), song, step * grid.quarters(), grid.barQuarters(), grid.count() * grid.quarters());
		if (!turns.active(song))
			return false;
		push({PhraseTouch::ERASE_STEP, 0.0, song, 0.0f, step, id.track, false, id.index()});
		return true;
	}

	bool PhraseRecorder::sweepRoll(PatternId id, double song, double position, double perSample, const SequencerGrid &grid, const Phrase &phrase)
	{
		auto &track = tracks[static_cast<std::size_t>(id.track)];
		track.paint = {};
		if (phrase.enabled && phrase.paint && !phrase.locked[NOTE_LANE])
			track.paint = {phrase.paintGrid(grid.barQuarters()), phrase.detached};
		track.writable = rewriting(id.track) && position >= 0.0 && (!phrase.enabled || (!phrase.drone && !phrase.locked[NOTE_LANE]));
		if (!track.writable)
			return false;
		const double end = phrase.enabled ? (phrase.looping() ? phrase.loopEnd : phrase.length) : grid.count() * grid.quarters();
		track.loopStart = phrase.enabled && phrase.looping() ? phrase.loopStart : 0.0;
		track.place = phrase.enabled ? position : std::fmod(song, end);
		track.grid = phrase.enabled ? phrase.quantize : Quantize{};
		if (track.paint.step > 0.0)
			track.grid = Quantize{track.paint.step};
		else if (!track.grid.on() && (!phrase.enabled || useGrid.load()))
			track.grid.grid = grid.quarters();
		track.turns.mode = static_cast<RewriteMode>(rewriteMode.load());
		track.turns.prepare(revision.load(), id.index(), song, track.place, grid.barQuarters(), end);
		if (!phrase.enabled || !track.turns.active(song))
			return false;
		// The renderer splits at each attack. Only cross this sample, even after a transport seek.
		const auto &notes = phrase.notes;
		const auto first = std::upper_bound(notes.begin(), notes.end(), position - perSample, [](double at, const auto &n) { return at < n.start; });
		if (first != notes.end() && first->start <= position)
			push({PhraseTouch::ERASE_NOTES, first->start, song, 0.0f, 0, id.track, false, id.index(), position});
		return true;
	}

	bool PhraseRecorder::pull(PhraseTouch &touch)
	{
		const auto scope = fifo.read(1);
		if (scope.blockSize1 == 0)
			return false;
		touch = queue[static_cast<std::size_t>(scope.startIndex1)];
		return true;
	}

	bool PhraseRecorder::pull(SungTouch &touch)
	{
		const auto scope = mouthFifo.read(1);
		if (scope.blockSize1 == 0)
			return false;
		touch = mouthQueue[static_cast<std::size_t>(scope.startIndex1)];
		return true;
	}

	void PhraseRecorder::moved(int module, const MouthMove &move, int note)
	{
		const auto &track = tracks[static_cast<std::size_t>(module)];
		if (!armed() || (listening.load(std::memory_order_relaxed) >> module & 1u) == 0 || !track.rolling)
			return;
		const bool speaks = move.what == MouthMove::What::Say || move.what == MouthMove::What::Sing;
		const SungTouch touch{move, track.position, track.song, module, note, speaks && startsRewrite(module)};
		const auto scope = mouthFifo.write(1);
		if (scope.blockSize1 > 0)
			mouthQueue[static_cast<std::size_t>(scope.startIndex1)] = touch;
	}

	bool PhraseRecorder::startsRewrite(int index)
	{
		auto &track = tracks[static_cast<std::size_t>(index)];
		if (!track.writable || !rewriting(index))
			return false;
		const double snapped = track.grid.on() ? Quantizer::nearest(track.grid, track.place) : track.place;
		return track.turns.start(track.place, snapped, track.loopStart);
	}

	void PhraseRecorder::push(const PhraseTouch &touch)
	{
		const auto scope = fifo.write(1);
		if (scope.blockSize1 > 0)
			queue[static_cast<std::size_t>(scope.startIndex1)] = touch;
	}

	void PhraseRecorder::idle()
	{
		for (auto &track : tracks)
			track.rolling = false;
	}

	void PhraseRecorder::watch(int index, double position, double song, std::uint32_t writes)
	{
		const auto place = static_cast<std::size_t>(index);
		auto &track = tracks[place];
		if (position < 0.0)
		{
			track.rolling = false;
			return;
		}
		const bool starting = !std::exchange(track.rolling, true), told = armed();
		const bool written = writes % 2 != 0 || std::exchange(track.writes, writes) != writes;
		track.position = position;
		track.song = song;
		if (told)
		{
			beats[place].store(song, std::memory_order_relaxed);
			places[place].store(position, std::memory_order_relaxed);
		}
		for (int t = LfoNone + 1; t < PHRASE_LANES; ++t)
		{
			const auto i = static_cast<std::size_t>(t);
			if (knobs[place][i] == nullptr)
				continue;
			const float value = knobs[place][i]->load(std::memory_order_relaxed);
			const bool inHand = held[place][i].load(std::memory_order_relaxed), turned = value != track.seen[i] && !written;
			track.seen[i] = value;
			if (starting)
			{
				track.moved[i] = song - 2.0 * PHRASE_TOUCH_QUARTERS;
				track.told[i] = track.moved[i];
				if (!inHand)
					continue;
			}
			if (!turned && !inHand)
				continue;
			track.moved[i] = song;
			// A knob held still goes on telling where it is.
			if (told && ((turned && !starting) || song - track.told[i] >= PHRASE_STEP_QUARTERS || song < track.told[i]))
			{
				track.told[i] = song;
				push({t, position, song, value, 0, index});
			}
		}
	}

	void PhraseRecorder::resetKeys()
	{
		down = {};
		for (auto &track : tracks)
			track.sounding = {};
	}

	// Monitor only the armed Paint tracks in the key of the take. Keep the
	// physical MIDI key for matching releases, even after stopping or retuning.
	void PhraseRecorder::perform(Engine &engine, int note, bool on, float velocity, unsigned modules, int root, int scale)
	{
		const auto raw = static_cast<std::size_t>(note);
		const unsigned takingNow = armed() ? listening.load() & modules : 0u;
		unsigned normal = modules, record = takingNow && on ? modules & engine.parts().hearing(note) : 0u;
		const bool drone = on && engine.startsDrone(note, modules);
		for (int m = 0; m < NUM_MODULES; ++m)
			if (const auto &body = engine.parts().body(m); body.holdsDrones && (modules >> m & 1u) != 0)
			{
				// Its roll keeps the note that is held, from the key that starts it to the one that ends it.
				if (on && body.keyboardEnabled)
					engine.turnDrones(m, note, [&](int held, bool sounds) { key(held, sounds ? velocity : 0.0f, 1u << m); });
				modules &= ~(1u << m);
			}
		if (drone)
			return;
		normal &= modules;
		record &= modules;
		const unsigned spoken = engine.parts().spoken(note); // the keys of a mouth are no notes
		record &= ~spoken;
		for (std::size_t t = 0; t < NUM_MODULES; ++t) // their notes come with what they say: moved()
			if ((engine.parts().mouths() >> t & 1u) != 0 && tracks[t].paint.step <= 0.0)
				record &= ~(1u << t);
		for (std::size_t t = 0; t < tracks.size(); ++t)
		{
			const unsigned bit = 1u << t;
			auto &track = tracks[t];
			auto &held = track.sounding[raw];
			if ((modules & ~spoken & bit) == 0)
				continue;
			const bool paint = on && (takingNow & bit) && track.rolling && track.paint.step > 0.0;
			if (!paint && !held)
				continue;
			normal &= ~bit;
			if (held)
			{
				const auto previous = std::exchange(held, 0);
				if (std::find(track.sounding.begin(), track.sounding.end(), previous) == track.sounding.end())
					engine.noteOff(previous - 1, on ? -1.0f : velocity, bit);
			}
			if (!on)
				continue;
			if (!paint)
			{
				normal |= bit;
				continue;
			}
			track.paint.root = root;
			track.paint.scale = scale;
			const int pitch = PhraseLine::nearest(note, MusicalScales::all()[static_cast<std::size_t>(scale)], root);
			held = static_cast<unsigned char>(pitch + 1);
			record = (record & ~bit) | (engine.parts().hearing(pitch) & bit);
			engine.noteOn(pitch, velocity, bit);
		}
		if (normal)
			on ? engine.noteOn(note, velocity, normal) : engine.noteOff(note, velocity, normal);
		key(note, on ? velocity : 0.0f, on ? record : modules, &engine); // once it is known what it sang
	}

	void PhraseRecorder::key(int note, float velocity, unsigned modules, const Engine *engine)
	{
		auto &pressed = down[static_cast<std::size_t>(note & 127)];
		const unsigned wanted = listening.load(std::memory_order_relaxed) & modules;
		const unsigned told = velocity > 0.0f ? wanted : std::exchange(pressed, 0u);
		if (!armed())
		{
			pressed = 0u;
			return;
		}
		if (velocity > 0.0f)
			pressed |= wanted;
		for (int t = 0; t < SEQ_TRACKS; ++t)
			if (auto &track = tracks[static_cast<std::size_t>(t)]; (told >> t & 1u) != 0 && track.rolling)
			{
				const bool first = velocity > 0.0f && startsRewrite(t);
				PhraseTouch touch{LfoNone, track.position, track.song, velocity > 0.0f && engine != nullptr ? engine->parts().strengthOf(t, velocity) : velocity, note, t, first}; // the roll keeps what was heard
				touch.paint = track.paint;
				if (velocity > 0.0f && engine != nullptr && place::isModule(t))
				{
					const auto sung = engine->sung(t, note);
					touch.word = sung.syllable;
					touch.holds = sung.tied;
				}
				push(touch);
			}
	}
}
