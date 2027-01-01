// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/rolls/PhrasePlayer.h"
#include "core/engine/Engine.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>
#include "core/feel/AttackField.h"
#include "core/gestures/GestureTargets.h"
#include "core/player/BreathConstants.hpp"

namespace instrument
{
	void PhrasePlayer::take(int t, bool playing, Engine &engine)
	{
		auto &track = tracks[static_cast<std::size_t>(t)];
		if (const auto pattern = playing ? cue.pattern(t) : PatternId{}; pattern != track.pattern)
		{
			track.pattern = pattern;
			track.fresh = true;
			track.keys.lift(t, engine);
		}
		track.phrase = playing && data.phrases.moves(track.pattern) ? data.phrases.acquire(track.pattern) : nullptr;
		track.led = leads(t, engine);
	}

	// Its curves, its breath and its rests go with its notes: whoever plays the keys of a module that the sequencer leaves alone hears none of them.
	bool PhrasePlayer::leads(int t, const Engine &engine) const
	{
		return data.tracks[static_cast<std::size_t>(t)].running.load() && (!place::isModule(t) || engine.parts().body(t).sequencerEnabled);
	}

	const Phrase *PhrasePlayer::led(int module) const
	{
		const auto &track = tracks[static_cast<std::size_t>(module)];
		return track.led ? track.phrase : nullptr;
	}

	bool PhrasePlayer::plays(int t, const Engine &engine) const
	{
		return tracks[static_cast<std::size_t>(t)].phrase != nullptr && tracks[static_cast<std::size_t>(t)].phrase->enabled && data.tracks[static_cast<std::size_t>(t)].running.load() &&
			   engine.parts().acceptsStep(t) && data.isAudible(t);
	}

	void PhrasePlayer::readSentence(int t, double position)
	{
		auto &track = tracks[static_cast<std::size_t>(t)];
		const auto &phrase = *track.phrase;
		track.sentence = phrase.sentenceEnd(position, breathing);
		if (!phrase.looping() || track.sentence + breathing <= phrase.loopEnd || phrase.noteAt(phrase.loopStart) == nullptr)
			return;
		const double after = phrase.sentenceEnd(phrase.loopStart, breathing);
		track.sentence = after + breathing > phrase.loopEnd ? std::numeric_limits<double>::infinity() : phrase.loopEnd + after - phrase.loopStart;
	}

	const PhraseNote *PhrasePlayer::listen(int t, double position, Engine &engine)
	{
		auto &track = tracks[static_cast<std::size_t>(t)];
		if (!plays(t, engine))
		{
			track.struck = NOTHING;
			return nullptr;
		}
		const double struck = position < track.struck ? NOTHING : track.struck; // the loop came round
		const PhraseNote *sung = nullptr;
		track.phrase->eachSounding(position, [&](const PhraseNote &note)
		{
			if (engine.parts().strikes(t, note.note))
			{
				if (note.start > struck)
					engine.strikeSequencerModule(t, note.note, note.velocity, track.phrase->locked[NOTE_LANE]);
			}
			else if (sung == nullptr)
				sung = &note;
			return true;
		});
		track.struck = position;
		return sung;
	}

	void PhrasePlayer::play(int t, double elapsed, Engine &engine, double perSample)
	{
		auto &track = tracks[static_cast<std::size_t>(t)];
		const double position = track.phrase != nullptr ? track.phrase->fold(elapsed) : -1.0;
		const bool erased = recorder && recorder->armed() && track.phrase &&
							recorder->sweepRoll(track.pattern, elapsed, position, perSample, data.trackGrid(track.pattern), *track.phrase);
		const bool inhales = track.phrase != nullptr && track.phrase->breathesIn(position) && engine.breathes(t);
		const auto *heard = erased ? nullptr : listen(t, position, engine);
		const auto *note = inhales ? nullptr : heard;
		const bool turned = track.fresh || position < track.position; // the loop came round, or the song moved back
		const double since = std::exchange(track.position, position);
		const bool together = track.phrase != nullptr && track.phrase->together();
		track.flexible = together && note && track.phrase->flexible && !track.phrase->locked[NOTE_LANE] && engine.parts().pitched(t, note->note);
		if (!together || note == nullptr)
			track.keys.lift(t, engine);
		else if (track.keys.play(t, track.phrase->ensemble && engine.parts().pitched(t, note->note) ? track.phrase->voices() : *track.phrase,
			position, since, turned, engine))
			readSentence(t, position);
		const bool sings = track.phrase != nullptr && track.phrase->voice && !together && plays(t, engine);
		if (sings ? track.line.play(t, *track.phrase, note, {position, pace, turned, track.fresh}, engine) : track.line.rest(t, engine) && track.phrase != nullptr)
			readSentence(t, position);
		slide(t, together || sings ? nullptr : note, turned, engine);
		track.fresh = false;
	}

	void PhrasePlayer::slide(int t, const PhraseNote *note, bool turned, Engine &engine)
	{
		auto &track = tracks[static_cast<std::size_t>(t)];
		const double position = track.position;
		if (note == nullptr)
		{
			if (track.sounding)
				engine.releaseSequencerModule(t);
			track.sounding = false;
			return;
		}
		if (track.sounding)
		{
			// A drone that fills the loop goes on across its seam without a new attack.
			const bool seam = turned && track.phrase->looping() && track.held.end() >= track.phrase->loopEnd &&
							  note->start <= track.phrase->loopStart && note->note == track.held.note;
			if (seam || (!track.fresh && note->start == track.held.start && note->note == track.held.note))
			{
				if (note->length != track.held.length || seam)
					readSentence(t, position);
				track.held.remember(*note);
				return;
			}
			// Two notes that overlap slide into each other, both ways.
			if (!turned && note->start < track.held.end() && track.held.start < note->end())
			{
				engine.glideSequencerModule(t, note->note, note->velocity);
				track.held.remember(*note);
				readSentence(t, position);
				return;
			}
			engine.releaseSequencerModule(t);
		}
		engine.triggerSequencerModule(t, note->note, note->velocity, {}, track.phrase->locked[NOTE_LANE]);
		track.sounding = true;
		track.held.remember(*note);
		readSentence(t, position);
	}

	void PhrasePlayer::render(Engine &engine, const OutputBuses &buses, const TransportState &transport, double sampleRate, int start, int count)
	{
		const bool playing = transport.playing && cue.scene() >= 0 && transport.bpm > 0.0;
		pace = std::max(1.0e-3, transport.bpm / SECONDS_PER_MINUTE);
		breathing = breath::QUICKEST * pace;
		bool any = false;
		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			auto &track = tracks[static_cast<std::size_t>(t)];
			take(t, playing, engine);
			any |= track.phrase != nullptr;
			if (track.phrase == nullptr && track.holds())
				play(t, 0.0, engine);
		}
		if (!any)
		{
			if (recorder != nullptr)
				recorder->idle();
			for (auto &p : data.phrasePositions)
				p.store(-1.0, std::memory_order_relaxed);
			engine.renderRange(buses, start, count);
			return;
		}

		const double perSample = transport.bpm / (SECONDS_PER_MINUTE * sampleRate);
		const int end = start + count;
		while (start < end)
		{
			// Half a sample ahead: a note starts on the sample nearest to its place.
			const double now = transport.ppq + (start + 0.5) * perSample;
			int until = end;
			for (int t = 0; t < SEQ_TRACKS; ++t)
			{
				const auto *phrase = tracks[static_cast<std::size_t>(t)].phrase;
				if (phrase == nullptr)
					continue;
				const double elapsed = now - cue.origin(t);
				play(t, elapsed, engine, perSample);
				const double position = phrase->fold(elapsed);
				if (recorder != nullptr)
					recorder->watch(t, position, elapsed, data.knobs.writes.load(std::memory_order_acquire));
				if (!phrase->enabled || (position < 0.0 && elapsed >= 0.0))
					continue; // no note of its own, or over
				const auto &line = tracks[static_cast<std::size_t>(t)].line;
				const double distance = std::min(phrase->nextChange(position) - position, phrase->voice ? line.untilWords(*phrase, position, pace) : std::numeric_limits<double>::infinity());
				if (distance < (end - start) * perSample)
					until = std::min(until, start + std::max(1, static_cast<int>(std::ceil(distance / perSample))));
			}
			engine.renderRange(buses, start, until - start);
			start = until;
		}
		for (std::size_t t = 0; t < tracks.size(); ++t)
			data.phrasePositions[t].store(tracks[t].phrase != nullptr ? tracks[t].position : -1.0, std::memory_order_relaxed);
	}

	void PhrasePlayer::stop(Engine &engine)
	{
		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			auto &track = tracks[static_cast<std::size_t>(t)];
			if (track.sounding)
				engine.releaseSequencerModule(t);
			track.keys.lift(t, engine);
			track.line.rest(t, engine);
			track = {};
			data.phrases.release(t);
		}
	}

	double PhrasePlayer::pitchOf(int module, int key, double ppq) const
	{
		const auto &track = tracks[static_cast<std::size_t>(module)];
		if (!track.phrase || !track.keys.any())
			return 0.0;
		return track.keys.offset(key, track.phrase->fold(ppq - cue.origin(module)));
	}

	double PhrasePlayer::waveOf(int module, int key, double ppq) const
	{
		const auto &track = tracks[static_cast<std::size_t>(module)];
		if (!track.phrase || !track.flexible || !track.keys.any())
			return 0.0;
		const auto *stroke = track.keys.stroke(key);
		return stroke && stroke->flexible() ? data.feel.motion(stroke->betweenPins(track.phrase->fold(ppq - cue.origin(module))), module) : 0.0;
	}

	double PhrasePlayer::untilRest(int module, double ppq) const
	{
		const auto &track = tracks[static_cast<std::size_t>(module)];
		return track.phrase != nullptr && track.holds() ? std::max(0.0, track.sentence - track.phrase->fold(ppq - cue.origin(module))) : -1.0;
	}

	double PhrasePlayer::untilNote(int module) const
	{
		const auto &track = tracks[static_cast<std::size_t>(module)];
		return led(module) != nullptr && track.phrase->enabled && track.position >= 0.0 && !track.holds() ? track.phrase->untilNote(track.position) : -1.0;
	}

	double PhrasePlayer::breathAt(int module) const
	{
		const auto &track = tracks[static_cast<std::size_t>(module)];
		if (led(module) == nullptr || track.phrase->curve(BREATH_LANE).empty() || inHand(module, BREATH_LANE))
			return -1.0;
		return Phrase::valueAt(track.phrase->curve(BREATH_LANE), std::max(0.0, track.position), false);
	}

	void PhrasePlayer::gestures(int module, double ppq, GestureFrame &frame) const
	{
		const auto *phrase = led(module);
		if (phrase == nullptr)
			return;
		// Past the end, a phrase that does not loop rests on its last values.
		const double elapsed = std::max(0.0, ppq - cue.origin(module)), folded = phrase->fold(elapsed);
		const double position = folded < 0.0 ? phrase->length : folded;
		for (int target = LfoNone + 1; target < PHRASE_LANES; ++target)
			if (const auto &curve = phrase->curve(target); !curve.empty() && !inHand(module, target))
				frame.set(target, Phrase::valueAt(curve, position, GestureTargets::isSwitch(target)));
	}
}
