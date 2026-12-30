// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/engine/Engine.h"
#include "core/feel/AttackField.h"
#include "core/drums/Drums.h"
#include "models/sequencer/SequencerData.h"
#include "core/modules/PlayerPairs.h"
#include <limits>
#include <utility>
#include "core/strings/MeendConstants.hpp"
#include "core/strings/StringSetConstants.hpp"
#include <algorithm>
#include <cmath>

namespace instrument
{
	void Engine::seat(int place, std::shared_ptr<Instrument> instrument)
	{
		jassert(place >= NUM_MODULES && place < place::COUNT);
		seatOf(place).sit(std::move(instrument));
	}

	void Engine::prepare(double sr, int, unsigned stems)
	{
		sampleRate = sr;
		mixdown.prepare(sr, stems);
		for (auto &in : inputs)
			in.prepare(sr);
		for (int slot = 0; slot < VOICE_POOL_SIZE; ++slot)
			(*bank)[slot].answer(ModularVoice::Answers::Elsewhere, answering);
		for (int k = 0; k < AUTO_WIRES; ++k)
			tanpuraVoices[k].answer(ModularVoice::Answers::Elsewhere, answering);
		answers.answer(ModularVoice::Answers::Shared, answering);
		for (auto &rig : rigs)
			rig.prepare(sr);
		for (auto &seat : seats)
			seat.prepare(sr);
		configureRigs(0, 0, true);
		mixdown.configure(model);
		for (auto &compressor : voiceCompressors)
			compressor.prepare(sr);
		light.prepare(sr);
		balance.prepare(sr);
		writtenHands.prepare(sr);
	}

	void Engine::reset()
	{
		feelClock = 0;
		replies.fill({});
		responding = false;
		balance.reset();
		if (feel)
			feel->reset();
		for (auto *keys : played)
			keys->reset();
		delays.clear();
		writtenHands.clear();
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			rigs[i].reset(model.modules[i], model.noteMaps[i], sampleRate);
			rigs[i].settle(model.modules[i], model.noteMaps[i]);
		}
		for (auto &seat : seats)
			seat.reset();
		sequencerVoice.reset();
		answers.reset();
		answering = {};
		for (int i = 0; i < AUTO_WIRES; ++i)
			tanpuraVoices[i].reset();
		std::fill_n(nextStroke, NUM_MODULES, 0);
		std::fill_n(countdown, NUM_MODULES, 0);
		for (auto &compressor : voiceCompressors)
			compressor.reset();
		mixdown.reset();
		for (auto &in : inputs)
			in.reset();
		blockTransport = {};
		nextLfoPpq = 0.0;
		pedals = {};
		setPitchWheel(meend::WHEEL_CENTRE);
		setModulationWheel(0.0);
		divergence = false;
		for (auto &module : roomNotes)
			for (auto &note : module)
				note.store(0.0f, std::memory_order_relaxed);
		light.reset();
	}

	// Another way of playing leaves the notes that sound to their own, unless it takes away what they stand on. A breath is a part of
	// the body it blows into: without it that is another one, in which what sounds would burst.
	bool Engine::endsNotes(const Model &next, int module) const
	{
		const auto &now = model.modules[module], &then = next.modules[module];
		if (now.exciter == then.exciter)
			return now.exciter == ExciterVoice && (now.vocal.style == vocal::Legacy) != (then.vocal.style == vocal::Legacy); // a drawn pulse is no singer
		return isBlown(now.exciter) || isBlown(then.exciter);
	}

	bool Engine::updateModel(const Model &m)
	{
		if (m.solvedSampleRate != sampleRate)
			return false;

		unsigned replaced = 0, turned = 0;
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			replaced |= model.modules[i].replacedBy(m.modules[i]) ? 1u << i : 0u;
			turned |= model.modules[i].turnedInto(m.modules[i]) ? 1u << i : 0u;
			if (endsNotes(m, i))
			{
				replaced |= 1u << i;
				turned |= 1u << i;
			}
		}
		unsigned off = 0, ended = replaced;
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			off |= model.modules[i].geom == GEOM_OFF ? 1u << i : 0u; // nothing of it sounds
			ended |= m.modules[i].geom == GEOM_OFF ? 1u << i : 0u;
		}
		const bool quiet = silent();
		model = m;
		configureRigs(turned & ~off, ended, quiet);
		mixdown.configure(model);

		for (auto *keys : played)
			keys->update(m, sampleRate, replaced, turned);
		for (int i = 0; feel && i < NUM_MODULES; ++i)
			if ((replaced >> i & 1u) != 0)
				feel->change(i);
		if (quiet)
		{
			mixdown.landFaders();
			for (int i = 0; i < NUM_MODULES; ++i)
				rigs[i].hearBody(model.noteMaps[i]);
		}
		if (sequencerVoice.isActive())
			sequencerVoice.updateLiveParams(m, sampleRate, turned);
		if (answers.isActive())
		{
			for (int i = 0; i < NUM_MODULES; ++i)
				if ((replaced >> i & 1u) != 0)
					answers.dropModule(i);
			answers.updateLiveParams(m, sampleRate, turned);
		}
		for (int i = 0; i < AUTO_WIRES; ++i)
			if (tanpuraVoices[i].isActive())
				tanpuraVoices[i].updateLiveParams(m, sampleRate, turned);
		for (int i = 0; i < NUM_MODULES; ++i)
			if (!m.modules[i].autoTanpura)
				nextStroke[i] = countdown[i] = 0;
		return true;
	}

	void Engine::setLevels(const MixLevels &moved)
	{
		if (moved.rank < model.rank)
			return;
		mixdown.setLevels(moved);
		if (silent())
			mixdown.landFaders();
	}

	unsigned Engine::drones() const
	{
		unsigned found = 0;
		for (int m = 0; m < NUM_MODULES; ++m)
			found |= model.modules[m].autoTanpura ? 1u << m : 0u;
		return found;
	}

	unsigned Engine::sounding() const
	{
		unsigned found = 0;
		for (int p = 0; p < place::PLAYED; ++p)
			found |= hasBody(p) ? 1u << p : 0u;
		return found;
	}

	bool Engine::hasBody(int p) const
	{
		return place::isModule(p) ? model.modules[p].geom != GEOM_OFF : seatOf(p).taken() && model.seat(p).count > 0;
	}

	unsigned Engine::hearing(int note) const
	{
		unsigned found = 0;
		for (int p = 0; p < place::PLAYED; ++p)
			found |= model.place(p).hearsKey(note) ? 1u << p : 0u;
		return found;
	}

	PadStrokes Engine::padStrokes(int module) const
	{
		PadStrokes counts;
		for (std::size_t pad = 0; pad < counts.size(); ++pad)
			counts[pad] = struckPads[module][pad].load(std::memory_order_relaxed);
		return counts;
	}

	bool Engine::silent() const
	{
		for (const auto &in : inputs)
			if (in.active())
				return false;
		if (responding || soundingNotes() > 0 || sequencerVoice.isActive() || answers.isActive() || std::any_of(seats.begin(), seats.end(), [](const Seat &seat) { return seat.sounds(); }))
			return false;
		for (int i = 0; i < NUM_MODULES; ++i)
			if (rigs[i].stands() && !rigs[i].resting())
				return false;
		return true;
	}

	bool Engine::pitched(int track, int key) const
	{
		if (!place::isModule(track))
			return false;
		const auto &voice = model.modules[track];
		return voice.keytrack && voice.drum == DrumFree && voice.jingles == JingleNone && sings(track, key) && !strikes(track, key);
	}

	int Engine::accompanyingKey(int track, int key, const std::bitset<MIDI_KEY_COUNT> &busy) const
	{
		if (!feel || !feel->hears(track) || fixedPart(track) || !pitched(track, key))
			return key;
		return feel->pitch(track, key, [&](int k) { return !busy[k] && pitched(track, k); });
	}

	bool Engine::fixedPart(int track) const
	{
		if (!place::isModule(track))
			return false;
		const auto &p = model.modules[track];
		return p.autoTanpura || (p.geom == GEOM_STRING && p.stringSet == Tanpura);
	}

	bool Engine::acceptsStep(int i) const
	{
		if (i < 0 || i >= place::PLAYED)
			return false;
		return place::isModule(i) ? model.modules[i].sequencerEnabled && !model.modules[i].autoTanpura
								  : hasBody(i) && model.place(i).sequencerEnabled;
	}

	double Engine::leanNow(int module) const { return feel ? feel->leanNow(module) : 0.0; }

	bool Engine::takesStroke(int module, int written, HandedStroke stroke)
	{
		stroke.lean = leanNow(module);
		return writtenHands.take(module, written, stroke);
	}

	double Engine::openTo(int track) const
	{
		if (!place::isModule(track) || fixedPart(track) || !isImpulsive(model.modules[track].exciter))
			return 0.0;
		const auto id = score->runningPattern(track);
		return id.valid() && !score->phrases.forceLocked(id) && !score->phrases.drones(id) ? model.place(track).mirror : 0.0;
	}

	float Engine::writtenEffort(int moduleIdx, float velocity, bool locked) { return nuance(moduleIdx, velocity, locked, leanNow(moduleIdx)); }

	float Engine::nuance(int moduleIdx, float velocity, bool locked, double lean)
	{
		if (!feel || !feel->performing() || fixedPart(moduleIdx))
			return velocity;
		if (!locked && lean <= FeelMirror::SILENT)
			return 0.0f; // the one it follows has stopped dead
		const auto *body = place::isModule(moduleIdx) ? &model.modules[moduleIdx] : nullptr;
		feel->accent(moduleIdx, velocity, body != nullptr && !PlayerPairs::partOf(body->geom, body->exciter, body->drum).percussion);
		const float effort = locked ? velocity : feel->articulate(moduleIdx, velocity, lean);
		if (place::isModule(moduleIdx))
			balance.struck(moduleIdx, velocity, effort);
		return effort;
	}

	// The sequencer has its own voice: it never steals a played note.
	void Engine::triggerSequencerModule(int moduleIdx, int noteNum, float velocity, const StepTouch &touch, bool locked)
	{
		if (!acceptsStep(moduleIdx) || !sings(moduleIdx, noteNum))
			return;
		if (const HandedStroke stroke{noteNum, velocity, touch, locked, false, leanNow(moduleIdx)}; !writtenHands.take(moduleIdx, noteNum, stroke))
			playWritten(moduleIdx, stroke);
	}

	void Engine::playWritten(int moduleIdx, const HandedStroke &stroke)
	{
		const auto &touch = stroke.touch;
		const float velocity = nuance(moduleIdx, stroke.velocity, stroke.locked, stroke.lean);
		if (velocity <= 0.0f)
			return;
		if (stroke.chord)
			return pressSequencerKey(moduleIdx, stroke.key, velocity, static_cast<float>(touch.hardness));
		const int noteNum = stroke.locked || touch.onBody ? stroke.key : accompanyingKey(moduleIdx, stroke.key);
		if (!place::isModule(moduleIdx))
			return seatOf(moduleIdx).startLine(noteNum, velocity, touch);
		triggerTrack(sequencerVoice, LINE_SLOT, moduleIdx, noteNum, velocity, touch, false);
	}

	void Engine::strikeSequencerModule(int moduleIdx, int noteNum, float velocity, bool locked)
	{
		if (!acceptsStep(moduleIdx))
			return;
		velocity = writtenEffort(moduleIdx, velocity, locked);
		if (velocity > 0.0f)
			playGestures(noteNum, std::min<double>(velocity, 1.0), 1u << moduleIdx);
	}

	void Engine::pressSequencerKey(int moduleIdx, int noteNum, float velocity, float contact)
	{
		if (!acceptsStep(moduleIdx) || velocity <= 0.0f)
			return;
		StepTouch touch;
		touch.hardness = contact;
		if (feel)
			feel->sounded();
		if (!place::isModule(moduleIdx))
			seatOf(moduleIdx).press(Seat::Player::Chords, noteNum, velocity, touch);
		else
		{
			openVoice(trackVoices.attack(model, noteNum, std::clamp<double>(velocity, 0.0, 1.0), sampleRate, 1u << moduleIdx));
			if (contact >= 0.0f)
				trackVoices.touchKey(moduleIdx, noteNum, touch);
		}
	}

	void Engine::strikeAhead(int module, const HandedStroke &stroke, int within)
	{
		if (!acceptsStep(module) || !sings(module, stroke.key))
			return;
		liftWritten(module, stroke.key, stroke.chord); // the hand leaves what it held
		playWritten(module, stroke);
		writtenHands.ahead(module, stroke.key, stroke.chord, within);
	}

	void Engine::liftWritten(int module, int key, bool chord)
	{
		if (!chord)
			restLine(module);
		else
			trackVoices.releaseKey(model, key, pedals, 1u << module);
	}

	void Engine::releaseSequencerKey(int moduleIdx, int noteNum)
	{
		if (writtenHands.lift(moduleIdx, noteNum, true))
			return;
		if (!place::isModule(moduleIdx))
			seatOf(moduleIdx).lift(Seat::Player::Chords, noteNum);
		else
			trackVoices.releaseKey(model, noteNum, pedals, 1u << moduleIdx);
	}

	void Engine::setGestures(const GestureSource *source)
	{
		sequencerVoice.follow(source);
		trackVoices.follow(source);
	}

	void Engine::tickTanpura()
	{
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			if (!model.modules[i].autoTanpura || !(droning >> i & 1u))
				continue;
			if (countdown[i] <= 0)
			{
				const int stroke = nextStroke[i];
				const int course = courses::TANPURA_ORDER[stroke];
				if (!model.modules[i].stringCourse || model.modules[i].stringCourse == course + 1)
					triggerTrack(tanpuraVoices[stroke], AUTO_SLOT + stroke, i, courses::TANPURA_KEYS[course],
						model.tanpuraTouch[i][stroke], {}, true);
				countdown[i] = model.tanpuraSamples[i][stroke];
				nextStroke[i] = (stroke + 1) % AUTO_WIRES;
			}
			--countdown[i];
		}
	}

	void Engine::triggerTrack(ModularVoice &voice, int slot, int moduleIdx, int noteNum, float velocity, const StepTouch &touch, bool automatic)
	{
		if (!voice.isActive())
		{
			voiceCompressors[slot].reset();
			voice.arm(model, sampleRate, automatic);
		}
		if (feel && !automatic)
			feel->sounded();
		voice.triggerModule(moduleIdx, noteNum, static_cast<double>(velocity), model, sampleRate, touch);
		mixdown.attack(slot, moduleIdx);
		rememberKeys(voice);
	}

	void Engine::glideSequencerModule(int moduleIdx, int noteNum, float velocity, const StepTouch &touch)
	{
		if (!acceptsStep(moduleIdx) || !sings(moduleIdx, noteNum))
			return;
		if (!place::isModule(moduleIdx))
			seatOf(moduleIdx).slideLine(noteNum, velocity, touch);
		else if (!sequencerVoice.isActive() || !sequencerVoice.glideModule(model, moduleIdx, noteNum, touch))
			triggerSequencerModule(moduleIdx, noteNum, velocity, touch);
	}

	void Engine::releaseSequencerModule(int moduleIdx)
	{
		if (!writtenHands.lift(moduleIdx, 0, false))
			restLine(moduleIdx);
	}

	void Engine::restLine(int moduleIdx)
	{
		if (!place::isModule(moduleIdx))
			seatOf(moduleIdx).endLine();
		else if (sequencerVoice.isActive())
		{
			sequencerVoice.releaseModule(moduleIdx);
			sequencerVoice.applyPedal(pedals);
		}
	}

	void Engine::playGestures(int note, double strength, unsigned modules)
	{
		for (int i = 0; i < NUM_MODULES; ++i)
			if (const int action = (modules >> i & 1u) != 0 ? model.noteMaps[i].gesture(note) : 0)
				rigs[i].strike(action, strength);
	}

	void Engine::ask(int module, int note, float velocity, const StepTouch &touch)
	{
		if (note < MIDI_NOTE_MIN || note > MIDI_NOTE_MAX)
			return;
		if (feel)
			feel->touch(note, velocity, 1u << module, false, pitched(module, note));
		const auto strength = std::clamp<double>(velocity, 0.0, 1.0);
		if (!place::isModule(module))
			return seatOf(module).press(Seat::Player::Hand, note, strength, touch);
		if (!touch.onBody)
			playGestures(note, strength, 1u << module);
		openVoice(voices.attack(model, note, strength, sampleRate, 1u << module, touch.onBody ? KeyboardVoices::Stroke::Direct : KeyboardVoices::Stroke::Asked));
		voices.touchKey(module, note, touch);
	}

	void Engine::leave(int module, int note)
	{
		if (!place::isModule(module))
			seatOf(module).lift(Seat::Player::Hand, note);
		else
			voices.releaseKey(model, note, pedals, 1u << module);
	}

	void Engine::noteOn(int note, float velocity, unsigned modules)
	{
		if (note < MIDI_NOTE_MIN || note > MIDI_NOTE_MAX)
			return;
		const auto strength = std::clamp<double>(velocity, 0.0, 1.0);
		unsigned now = 0;
		for (int p = 0; p < place::PLAYED; ++p)
		{
			if ((modules >> p & 1u) == 0)
				continue;
			const auto &place = model.place(p);
			if (place.hearsKey(note))
				playGestures(note, strength, 1u << p);
			if (!delays.press(p, note, velocity, std::llround(place.waitFor(strength) * sampleRate)))
				now |= 1u << p;
		}
		if (now != 0)
			pressKey(note, velocity, now, KeyboardVoices::Stroke::Press);
	}

	void Engine::pressKey(int note, float velocity, unsigned places, KeyboardVoices::Stroke stroke)
	{
		eachSeat(places, [&](Seat &seat, int p)
			{
				if (model.place(p).hearsKey(note))
					seat.press(Seat::Player::Hand, note, std::clamp<double>(velocity, 0.0, 1.0));
			});
		if (const unsigned modules = places & KeyboardVoices::ALL_MODULES)
			openVoice(voices.attack(model, note, velocity, sampleRate, modules, stroke));
	}

	void Engine::playDelayedKeys()
	{
		DelayedKey event;
		while (delays.pop(event))
			if (event.press)
				pressKey(event.key, event.velocity, 1u << event.module, KeyboardVoices::Stroke::Late);
			else
				liftKey(event.key, event.velocity, 1u << event.module);
		delays.advance();
	}

	void Engine::liftKey(int note, float velocity, unsigned modules)
	{
		eachSeat(modules, [&](Seat &seat, int) { seat.lift(Seat::Player::Hand, note, velocity); });
		modules &= KeyboardVoices::ALL_MODULES;
		if (modules != 0 && voices.releaseKey(model, note, pedals, modules))
			openVoice(voices.attackOnRelease(model, note, velocity, sampleRate, pedals, modules));
	}

	void Engine::openVoice(int slot)
	{
		if (slot < 0)
			return;
		for (int m = 0; m < NUM_MODULES; ++m)
			mixdown.attack(slot, m);
		voiceCompressors[slot].reset();
		rememberKeys((*bank)[slot]);
	}

	void Engine::rememberKeys(const ModularVoice &voice)
	{
		for (int m = 0; m < NUM_MODULES; ++m)
			if (voice.holdsModule(m))
				answers.rememberKey(m, voice.keyOf(m));
	}

	void Engine::noteOff(int note, float velocity, unsigned modules)
	{
		if (note < MIDI_NOTE_MIN || note > MIDI_NOTE_MAX)
			return;
		unsigned now = 0;
		for (int p = 0; p < place::PLAYED; ++p)
			if ((modules >> p & 1u) != 0 && !delays.lift(p, note, velocity))
				now |= 1u << p;
		if (now != 0)
			liftKey(note, velocity, now);
	}

	void Engine::setSeatHands(double HandControls::*control, double value, unsigned places)
	{
		eachSeat(places, [&](Seat &seat, int) { seat.setHand(control, value); });
	}

	void Engine::setPressure(double amount, unsigned modules)
	{
		const double pressed = std::clamp(amount, 0.0, 1.0);
		voices.applyPressure(pressed, modules);
		setSeatHands(&HandControls::pressure, pressed, modules);
	}

	void Engine::setKeyPressure(int note, double amount, unsigned modules)
	{
		const double pressed = std::clamp(amount, 0.0, 1.0);
		voices.applyKeyPressure(note, pressed, modules);
		eachSeat(modules, [&](Seat &seat, int) { seat.setKeyPressure(note, pressed); });
	}

	void Engine::setSustainPedal(bool down, unsigned modules)
	{
		setPedalValue(down ? damper::FULL : 0, modules);
	}

	void Engine::setPitchWheel(int value, unsigned modules)
	{
		const double travel = value - meend::WHEEL_CENTRE;
		const double share = travel / (travel > 0.0 ? meend::WHEEL_TOP - meend::WHEEL_CENTRE : meend::WHEEL_CENTRE);
		voices.applyWheel(share, modules); // keyboard notes only: the sequencer is not under the player's fingers
		setSeatHands(&HandControls::wheel, share, modules);
	}

	void Engine::setModulationWheel(double depth, unsigned modules)
	{
		const double turned = std::clamp(depth, 0.0, 1.0);
		voices.applyVibrato(turned, modules);
		setSeatHands(&HandControls::vibrato, turned, modules);
	}

	void Engine::restHands(unsigned modules)
	{
		if (feel)
			for (int t = 0; t < SEQ_TRACKS; ++t)
				if (const auto &heard = feel->listener(t); (heard.players() & modules) != 0)
				{
					answered[t] = heard.stamp();
					finishReply(t);
				}
		if (feel)
			feel->release(modules);
		setPitchWheel(meend::WHEEL_CENTRE, modules);
		setModulationWheel(0.0, modules);
		setPressure(0.0, modules);
		setPedalValue(0, modules);
	}

	void Engine::setPedalValue(int value, unsigned modules)
	{
		const double lift = static_cast<double>(std::clamp(value, 0, damper::FULL)) / damper::FULL;
		if (feel)
			feel->pedal(modules, damper::holds(lift));
		eachSeat(modules, [&](Seat &seat, int) { seat.setPedal(lift); });
		unsigned raised = 0; // those whose pedal held their keys until now
		for (int m = 0; m < NUM_MODULES; ++m)
			if (modules >> m & 1u)
			{
				auto &pedal = pedals[static_cast<std::size_t>(m)];
				raised |= damper::holds(pedal) && !damper::holds(lift) ? 1u << m : 0u;
				pedal = lift;
			}
		for (auto *keys : played)
			for (int index : *keys)
			{
				auto &v = (*keys)[index];
				if (!v.isActive() || v.isFading())
					continue;
				if (raised != 0 && v.isSustainedByPedal())
					v.liftPedal(raised);
				v.applyPedal(pedals);
			}
		if (sequencerVoice.isActive())
			sequencerVoice.applyPedal(pedals);
	}

	void Engine::render(juce::AudioBuffer<float> &buffer)
	{
		beginBlock();
		renderRange(buffer, 0, buffer.getNumSamples());
		endBlock();
	}

	void Engine::followDrones()
	{
		const unsigned wanted = blockTransport.playing ? dronesRolling : dronesResting, stopped = droning & ~wanted;
		for (int m = 0; m < NUM_MODULES; ++m)
			if (stopped >> m & 1u)
			{
				nextStroke[m] = countdown[m] = 0;
				for (int i = 0; i < AUTO_WIRES; ++i)
					if (tanpuraVoices[i].isActive())
						tanpuraVoices[i].releaseModule(m);
			}
		droning = wanted;
	}

	void Engine::beginBlock(const TransportState &transport)
	{
		if (feel)
		{
			if (score)
			{
				unsigned listening = 0;
				for (int t = 0; t < SEQ_TRACKS; ++t)
					listening |= model.place(t).feel ? 1u << t : 0u;
				feel->listen(listening);
				const auto players = musicians();
				for (int t = 0; t < SEQ_TRACKS; ++t)
				{
					feel->stretch(t, model.place(t).feelRange);
					// A module plays the hands with voices of their own. Elsewhere one instrument plays all: its track must be silent.
					feel->hearSound(t, hasBody(t) && (place::isModule(t) || !score->tracks[t].running.load()));
					feel->share(t, players.handsOf(t));
					feel->join(t, place::isModule(t) && PlayerPairs::partOf(model.modules[t].geom, model.modules[t].exciter, model.modules[t].drum).percussion, openTo(t));
				}
			}
			feel->behave(model.feel);
			feel->begin(transport, sampleRate);
			for (int i = 0; i < input::COUNT; ++i)
				feel->calibrate(i, model.seat(place::FIRST_INPUT + i).listening);
		}
		if (transport.playing && !blockTransport.playing)
			balance.align();
		if (!transport.playing && blockTransport.playing)
			writtenHands.clear(); // no hand is on its way any more
		blockTransport = transport;
		followDrones();
		// Keep tempo-synced modulation moving for live notes while the sequencer is stopped.
		if (!transport.playing)
			blockTransport.ppq = nextLfoPpq;
		mixdown.beginBlock();
		blockSamples = 0;
	}

	void Engine::shine()
	{
		for (light.advance(blockSamples, mixdown.power()); light.due(); light.step())
		{
			if (light.slot() < RENDER_VOICES)
			{
				const int stroke = light.slot() - AUTO_SLOT;
				voiceAt(light.slot()).shine(light.picture(), model, stroke >= 0 && stroke < AUTO_WIRES ? courses::TANPURA_ORDER[stroke] : -1);
				continue;
			}
			for (int m = 0; m < NUM_MODULES; ++m)
				rigs[m].shine(light.picture().modules[static_cast<std::size_t>(m)], model.noteMaps[m]);
		}
	}

	void Engine::endBlock()
	{
		for (auto *keys : played)
			keys->collect();
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			const Lungs *lungs = nullptr;
			for (int i = 0; i < RENDER_VOICES; ++i)
			{
				auto &voice = voiceAt(i);
				if (lungs == nullptr)
					lungs = voice.lungs(m);
				if (const unsigned strokes = voice.takeStrokes(m))
					for (int pad = 0; pad < DRUM_PADS; ++pad)
						if ((strokes >> pad & 1u) != 0)
							struckPads[m][pad].fetch_add(1u, std::memory_order_relaxed);
				const unsigned attacks = voice.takeAttacks(m);
				if (model.modules[m].geom != GEOM_OFF) // a module that is off sounds nothing, though its track plays
					light.struck(m, attacks);
				const bool playing = model.modules[m].geom != GEOM_OFF && voice.holdsModule(m);
				roomNotes[m][i].store(playing ? static_cast<float>(voice.getModuleNote(m) + 1.0) : 0.0f, std::memory_order_relaxed);
			}
			moduleAir[m].store(lungs != nullptr ? static_cast<float>(lungs->air()) : -1.0f, std::memory_order_relaxed);
			moduleInhales[m].store(lungs != nullptr && lungs->inhaling(), std::memory_order_relaxed);
		}
		mixdown.endBlock();
		shine();
	}

	void Engine::hearHands(const ModularVoice &voice)
	{
		if (!voice.isActive())
			return;
		for (int m = 0; m < NUM_MODULES; ++m)
			if (const double level = mixdown.level(m); level > feel::FAINT_FADER && feel->hearsSound(m)) // as played, wherever its fader is
			{
				const double scale = mixdown.inputUnits() / level;
				feel->collectHands(m, scale * voice.getModuleOutputLeft(m), scale * voice.getModuleOutputRight(m));
			}
	}

	void Engine::mixVoice(ModularVoice &v, int index, ModuleSignals &modules, double transportPpq, double bpm)
	{
		if (!v.isActive())
			return;

		auto &compressor = voiceCompressors[index];
		v.tick(model, transportPpq, bpm, blockTransport.grid.barQuarters(), blockTransport.barOrigin);
		if (v.takeDivergence())
		{
			// A diverged module may have driven this note's compressor envelope hard before it was silenced.
			// Reset this voice alone so its healthy modules are not kept ducked by the broken one.
			compressor.reset();
			divergence = true;
		}
		double voiceLeft = 0.0, voiceRight = 0.0;
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			voiceLeft += v.getModuleOutputLeft(m) * mixdown.gate(m);
			voiceRight += v.getModuleOutputRight(m) * mixdown.gate(m);
		}
		const double voiceGain = compressor.gainFor(voiceLeft * mixdown.masterGain(), voiceRight * mixdown.masterGain());
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			const double gain = rigs[m].noteShare(voiceGain * mixdown.gate(m));
			const double mono = v.getModuleOutput(m) * gain;
			const double left = v.getModuleOutputLeft(m) * gain, right = v.getModuleOutputRight(m) * gain;
			modules.source[m] += mono;
			modules.left[m] += left;
			modules.right[m] += right;
			if (model.modules[m].geom != GEOM_OFF)
				mixdown.emit(index, m, v.getModuleNote(m), mono, left, right);
		}
	}

	// A diverged module has been silenced in its voice, but the room and the output stages still hold what it fed
	// them before reaching the limit: cleared at once, the other modules sound again instead of being ducked.
	void Engine::clearAfterDivergence()
	{
		for (int i = 0; i < NUM_MODULES; ++i)
			rigs[i].reset(model.modules[i], model.noteMaps[i], sampleRate);
		mixdown.clear();
		divergence = false;
	}

	void Engine::renderRange(juce::AudioBuffer<float> &buffer, int startSample, int numSamples)
	{
		OutputBuses buses;
		buses.mainLeft = buffer.getWritePointer(0);
		buses.mainRight = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : nullptr;
		renderRange(buses, startSample, numSamples);
	}

	void Engine::configureRigs(unsigned turned, unsigned ended, bool quiet)
	{
		for (int i = 0; i < NUM_MODULES; ++i)
			rigs[i].configure(model.modules[i], model.noteMaps[i], sampleRate,
				(turned >> i & 1u) == 0 ? 0.0 : (ended >> i & 1u) != 0 ? SOUND_CHANGE_FADE_SECONDS : BODY_TURN_SECONDS, quiet);
		for (int p = NUM_MODULES; p < place::COUNT; ++p)
			seatOf(p).configure(model.seat(p));
		for (int p = place::FIRST_INPUT; p < place::COUNT; ++p)
			inputs[p - place::FIRST_INPUT].configure(model.seat(p));
	}

	void Engine::exchangeBridgeMotion()
	{
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			auto &rig = rigs[i];
			const auto &map = model.noteMaps[i];
			if (!rig.follow(model.modules[i], map))
				continue;
			const double pedal = pedals[static_cast<std::size_t>(i)];
			eachVoice([&](ModularVoice &voice)
			{
				if (const double grip = voice.grip(i, pedal, map.bodied()); grip > 0.0)
					rig.attach(voice.body(i), grip);
			});
			rig.exchange(pedal == 1.0);
		}
	}

	// The soundboard is a single fixed source even in key distance mode.
	void Engine::radiateRigs(ModuleSignals &boards)
	{
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			const auto &map = model.noteMaps[m];
			if (!rigs[m].stands() || rigs[m].resting())
				continue;
			const double signal = rigs[m].radiate(model.modules[m], map, sampleRate, mixdown.gate(m));
			boards.source[m] = signal;
			boards.left[m] = signal * rigs[m].left;
			boards.right[m] = signal * rigs[m].right;
		}
	}

	bool Engine::followsScore(int track) const
	{
		if (!blockTransport.playing || !feel->hears(track) || !acceptsStep(track) || fixedPart(track) || !score->isAudible(track))
			return false;
		// A stopped track or an unlaunched scene is not an empty part.
		const auto id = score->runningPattern(track);
		return id.valid() && !score->phrases.notesLocked(id) && !(place::isModule(track) && model.modules[track].geom == GEOM_OFF);
	}

	bool Engine::isBlank(PatternId id) const
	{
		// Written attacks already supply their own articulation.
		if (score->phrases.enabled(id))
			return !score->phrases.hasNotes(id);
		const auto &steps = score->steps(id);
		return std::none_of(steps.begin(), steps.begin() + score->trackGrid(id).count(), [](const auto &step) { return step.gate.load(); });
	}

	bool Engine::canAnswer(int track) const { return model.place(track).fillsBlank && followsScore(track) && isBlank(score->runningPattern(track)); }

	bool Engine::follows() const { return feel != nullptr && score != nullptr && feel->performing(); }

	bool Engine::addsStrokes(int module) const { return follows() && place::isModule(module) && followsScore(module) && !isBlank(score->runningPattern(module)); }

	bool Engine::entersNext(int module) const
	{
		if (!follows() || !place::isModule(module) || !feel->hears(module) || !acceptsStep(module) || fixedPart(module) || !score->isAudible(module))
			return false;
		const auto &track = score->tracks[static_cast<std::size_t>(module)];
		const auto &body = model.modules[module];
		return track.requested.load() && !track.running.load() && body.geom != GEOM_OFF && (body.exciter == ExciterShake || Drums::playsStrokes(body));
	}

	const FeelFigure &Engine::heardBy(int module) const { return feel->listener(module).heard(); }

	double Engine::fullness(int module) const { return feel->fullness(module); }

	unsigned Engine::handsOf(int module) const { return musicians().handsOf(module); }

	Players Engine::musicians() const
	{
		Players players;
		PlayerPairs::Parts parts{};
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			players.who[static_cast<std::size_t>(m)] = model.place(m).player;
			parts[static_cast<std::size_t>(m)] = PlayerPairs::partOf(model.modules[m].geom, model.modules[m].exciter, model.modules[m].drum);
		}
		return PlayerPairs::allowed(players, parts);
	}

	Pocket Engine::pocket(int module, const SequencerGrid &grid, double barOrigin) const { return feel->pocket(module, grid, barOrigin); }

	double Engine::crowd(int module) const { return feel->crowd(module); }

	double Engine::rising(int module) const { return feel->rising(module); }

	void Engine::addStroke(int module, int key, float velocity, float share)
	{
		if (acceptsStep(module) && sings(module, key)) // a light stroke stays as far under the others when everything grows
			triggerTrack(sequencerVoice, LINE_SLOT, module, key, share * feel->articulate(module, velocity), {}, false);
	}

	void Engine::finishReply(int t)
	{
		liftReply(t);
		replies[t] = {};
	}

	void Engine::liftReply(int t)
	{
		auto &reply = replies[t];
		if (reply.key >= 0)
		{
			if (place::isModule(t))
				companions.releaseKey(model, reply.key, {}, 1u << t);
			else
				seatOf(t).lift(Seat::Player::Feel, reply.key);
		}
		reply.key = -1;
		reply.sustain = false;
	}

	void Engine::prepareReply(int t)
	{
		const auto &heard = feel->listener(t);
		const auto &hand = heard.gesture();
		if (!feel->performing() || hand.start < 0.0 || (heard.players() & (1u << t)) != 0 || !canAnswer(t))
			return finishReply(t);
		auto &r = replies[t];
		// A lift releases the sustained gesture. It is not a new onset.
		if (heard.resolving())
		{
			r.sustain = false;
			return;
		}
		const int tonic = score->keyRoot.load();
		const auto &mode = MusicalScales::all()[static_cast<std::size_t>(score->keyScale.load())];
		const auto &net = feel->relations();
		const int lead = hand.key >= 0 ? hand.key : feel::MIDDLE + tonic;
		// Fingers of a real chord rarely land on the same sample.
		const auto chord = heard.harmony() | net.heldChord(1u << t);
		unsigned occupied = 1u << (lead % OCTAVE_SEMITONES);
		for (int u = 0; u < t; ++u)
			if (replies[u].key >= 0 && !(place::isModule(u) && Drums::playsStrokes(model.modules[u])))
				occupied |= 1u << (replies[u].key % OCTAVE_SEMITONES);
		const double memory = feel->memory(), since = hand.start - r.last;
		if (r.last < 0.0 || since < 0.0)
			r.effort = 0.0;
		else
			r.effort *= std::exp(-since / memory);
		r.last = hand.start;
		const double load = r.effort / (1.0 + r.effort);
		const bool drum = place::isModule(t) && Drums::playsStrokes(model.modules[t]);
		const int rest = drum ? FIRST_PAD_KEY : SEQ_DEFAULT_NOTES[t] + static_cast<int>(std::lround((lead - feel::MIDDLE) * net.yield()));
		const int centre = r.previous < 0 ? rest : static_cast<int>(std::lround(rest + load * (r.previous - rest)));
		// Changing a sounding voice costs energy. A common tone can win
		// across different chords, while a dissonance can still resolve.
		double best = std::numeric_limits<double>::infinity();
		int note = -1;
		for (int k = SEQ_NOTE_MIN; k <= SEQ_NOTE_MAX; ++k)
		{
			if (!sings(t, k) || (drum ? !Drums::answers(model.modules[t], k) : !mode.has(k - tonic)))
				continue;
			const double inertia = r.key < 0 || r.key == k ? 0.0 : net.yield() + load;
			const double energy = drum ? std::abs(k - centre) : net.relation(k, lead, centre, occupied, chord) + inertia;
			if (energy < best)
			{
				best = energy;
				note = k;
			}
		}
		if (note < 0)
			return;
		const double distance = drum ? 0.0 : std::abs(note - lead) / static_cast<double>(OCTAVE_SEMITONES);
		const double travel = net.yield() * (1.0 + distance + load) / (1.0 + hand.strength + distance);
		const double span = sampleRate * memory * net.releaseShare();
		const double projection = 1.0 / (1.0 + net.yield() * distance * distance);
		const double drive = projection * hand.strength * (1.0 - travel) - load * travel;
		const int length = std::max(1, static_cast<int>(std::lround(span * (1.0 - travel))));
		if (!drum && r.key == note)
		{
			r.sustain = feel->sustaining(t);
			r.remaining = std::max(length, r.remaining);
			return;
		}
		r.sustain = false;
		if (drive <= 0.0)
			return;
		// The attack shares the input timestamp. The wave colours it
		// without imposing a second clock or waiting for the next peak.
		if (r.key >= 0)
			liftReply(t);
		feel->sounded();
		const float strength = static_cast<float>(drive * std::sqrt(feel->drive(t)));
		r.previous = r.key = note;
		r.effort += strength * strength;
		r.remaining = length;
		r.sustain = !drum && feel->sustaining(t);
		StepTouch touch;
		if (place::isModule(t))
		{
			openVoice(companions.attack(model, note, strength, sampleRate, 1u << t, KeyboardVoices::Stroke::Asked));
			companions.touchKey(t, note, touch);
		}
		else
			seatOf(t).press(Seat::Player::Feel, note, strength, touch);
	}

	void Engine::playReplies()
	{
		if (std::exchange(observed, feel->stamp()) != feel->stamp())
		{
			feelClock = 0;
			for (int t = 0; t < SEQ_TRACKS; ++t)
				if (const auto now = feel->listener(t).stamp(); std::exchange(answered[t], now) != now)
					prepareReply(t);
		}
		responding = false;
		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			auto &r = replies[t];
			if (r.key < 0)
				continue;
			if (!(r.sustain && feel->sustaining(t)) && --r.remaining <= 0)
				liftReply(t);
			else
				responding = true;
		}
	}

	void Engine::weighDrones()
	{
		holding = 0;
		for (int m = 0; m < NUM_MODULES; ++m)
			if (score->isAudible(m) && hasBody(m))
			{
				const auto id = score->runningPattern(m);
				if (((droning >> m & 1u) != 0 && model.modules[m].autoTanpura) || (acceptsStep(m) && id.valid() && score->phrases.drones(id)))
					holding |= 1u << m;
			}
	}

	void Engine::followTouch()
	{
		weighDrones();
		for (int t = 0; t < NUM_MODULES; ++t)
		{
			if (feel->lift(t) != 0.0 && acceptsStep(t) && hasBody(t) && !fixedPart(t) && score->isAudible(t))
			{
				const auto id = score->runningPattern(t);
				if (id.valid() && !score->phrases.notesLocked(id))
				{
					feel->conduct(t, !score->phrases.forceLocked(id), !score->phrases.hardnessLocked(id));
					continue;
				}
			}
			feel->dials[t].clear();
		}
	}

	void Engine::renderRange(const OutputBuses &buses, int startSample, int numSamples)
	{
		const double ppqPerSample = blockTransport.bpm > 0.0 && sampleRate > 0.0
			? blockTransport.bpm / (SECONDS_PER_MINUTE * sampleRate)
			: 0.0;
		nextLfoPpq = blockTransport.ppq + static_cast<double>(startSample + numSamples) * ppqPerSample;
		blockSamples += numSamples;
		// A launch or stop can take effect at a bar inside this block.
		if (score && responding)
			for (int t = 0; t < SEQ_TRACKS; ++t)
				if (replies[t].key >= 0 && (!feel->performing() || !canAnswer(t)))
					finishReply(t);
		SpotSignals others;
		int ahead = 0; // samples the instruments of the other places have rendered
		for (int i = 0; i < numSamples; ++i)
		{
			const double transportPpq = blockTransport.ppq + static_cast<double>(startSample + i) * ppqPerSample;
			ModuleSignals modules, boards;
			playDelayedKeys();
			if (!writtenHands.idle())
				writtenHands.tick([this](int module, const HandedStroke &stroke) { playWritten(module, stroke); }, [this](int module, int key, bool chord) { liftWritten(module, key, chord); });
			if (score && (responding || observed != feel->stamp()))
				playReplies();
			if (model.gestures.movingPlaces)
				mixdown.moveSources(model, transportPpq, blockTransport.bpm, blockTransport.grid.barQuarters());
			mixdown.advance();
			for (int m = 0; m < NUM_MODULES; ++m)
				model.modules[m].outMix = mixdown.level(m);
			if (droning != 0)
				tickTanpura();
			exchangeBridgeMotion();
			answers.showBodies();
			if (score && --feelClock <= 0)
			{
				followTouch();
				feelClock = LFO_CONTROL_INTERVAL_SAMPLES;
			}
			auto *motion = score ? feel->dials.data() : nullptr;
			for (auto *keys : played)
				for (int voice : *keys)
				{
					(*keys)[voice].followTouch(keys == &voices ? nullptr : motion);
					mixVoice((*keys)[voice], voice, modules, transportPpq, blockTransport.bpm);
					if (keys == &voices && feel)
						hearHands((*keys)[voice]);
				}
			sequencerVoice.followTouch(motion);
			mixVoice(sequencerVoice, LINE_SLOT, modules, transportPpq, blockTransport.bpm);
			for (int k = 0; k < AUTO_WIRES; ++k)
				if (tanpuraVoices[k].isActive())
					mixVoice(tanpuraVoices[k], AUTO_SLOT + k, modules, transportPpq, blockTransport.bpm);
			for (int p = place::FIRST_INPUT; p < place::COUNT; ++p)
			{
				const auto sound = inputs[p - place::FIRST_INPUT].read(model.seat(p), p, startSample + i, buses, mixdown.level(p), mixdown.gate(p), mixdown.masterGain(), others, answering);
				if (feel)
					feel->collect(p - place::FIRST_INPUT, sound);
			}
			if (feel)
				feel->hear(i);
			if (const unsigned woken = answers.hearCalls(model, sampleRate))
				for (int m = 0; m < NUM_MODULES; ++m)
					if ((woken >> m & 1u) != 0)
						mixdown.attack(ANSWER_SLOT, m);
			mixVoice(answers, ANSWER_SLOT, modules, transportPpq, blockTransport.bpm);
			for (int m = 0; m < NUM_MODULES; ++m)
				answering.response[m] = answers.isActive() ? mixdown.masterGain() * std::max(std::abs(answers.getModuleOutputLeft(m)), std::abs(answers.getModuleOutputRight(m))) : 0.0;
			answering.turn();
			if (divergence)
				clearAfterDivergence();
			radiateRigs(boards);
			if (feel && feel->performing())
			{
				for (int m = 0; m < NUM_MODULES; ++m)
					balance.collect(m, modules.left[m] + boards.left[m], modules.right[m] + boards.right[m]);
				if (balance.turn(holding))
					for (int m = 0; m < NUM_MODULES; ++m)
						feel->settleAt(m, model.feel.restsOnDrone && (holding >> m & 1u) == 0 ? balance.rest(m) : 0.0);
			}
			if (ahead == 0)
			{
				ahead = 1 + delays.quiet(std::min(numSamples - i, Seat::MOST_AHEAD) - 1);
				auto here = blockTransport;
				here.ppq = transportPpq;
				eachSeat(place::EVERY, [&](Seat &seat, int) { seat.render(here, ahead); });
			}
			--ahead;
			eachSeat(place::EVERY, [&](Seat &seat, int p)
			{
				seat.read(p, mixdown.level(p) * mixdown.gate(p), others);
				if (feel && p < place::PLAYED && feel->hearsSound(p))
				{
					const double sound = mixdown.inputUnits() * seat.sounding();
					feel->collectHands(p, sound, sound);
				}
			});
			mixdown.mix(modules, boards, others, buses, startSample + i);
		}
		if (feel)
			feel->advance(numSamples);
	}
}
