// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/Engine.h"
#include "core/BodyConstants.hpp"
#include "core/StringSetConstants.hpp"
#include "core/MeendConstants.hpp"
#include "core/PanLaw.h"
#include <algorithm>
#include <cmath>

namespace instrument
{
	void Engine::prepare(double sr, int, unsigned stems)
	{
		sampleRate = sr;
		for (int m = 0; m < NUM_MODULES; ++m)
			if ((stems & (1u << m)) == 0)
				stemRooms[m].reset();
			else if (!stemRooms[m])
				stemRooms[m] = std::make_unique<RoomDSP>();
		eachRoom([sr](RoomDSP &r) { r.prepare(sr); });
		for (auto &rig : rigs)
			rig.prepare(sr, RIG_REST_SECONDS);
		configureBridges();
		configureRooms();
		output.prepare(sr);
		for (auto &stem : stemOutputs)
			stem.prepare(sr);
		for (auto &compressor : voiceCompressors)
			compressor.prepare(sr);
		light.prepare(sr);
		for (int m = 0; m < NUM_MODULES; ++m)
			gates[m].snap(gateTarget(m));
		roomPrepared = true;
	}

	void Engine::reset()
	{
		for (auto *keys : played)
			keys->reset();
		delays.clear();
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			drones[i].configure(model.modules[i], model.noteMaps[i], sampleRate, true);
			solo[i] = model.noteMaps[i].pianoKeys && model.modules[i].boardSolo ? 1.0 : 0.0;
			tarabSolo[i] = model.noteMaps[i].tarab.solo ? 1.0 : 0.0;
			tarabLevel[i] = model.noteMaps[i].tarab.level;
			bodyShare[i] = model.noteMaps[i].listen;
			gates[i].snap(gateTarget(i));
		}
		for (auto &filter : lid)
			filter.reset();
		for (auto &bridge : bridges)
			bridge.reset();
		for (auto &strings : freeStrings)
			strings.reset();
		for (auto &wires : sympatheticWires)
			wires.reset();
		sequencerVoice.reset();
		for (int i = 0; i < AUTO_WIRES; ++i)
			tanpuraVoices[i].reset();
		std::fill_n(nextStroke, NUM_MODULES, 0);
		std::fill_n(countdown, NUM_MODULES, 0);
		for (auto &compressor : voiceCompressors)
			compressor.reset();
		if (roomPrepared)
			eachRoom([](RoomDSP &r) { r.reset(); });
		output.reset();
		for (auto &stem : stemOutputs)
			stem.reset();
		blockTransport = {};
		nextLfoPpq = 0.0;
		pedals = {};
		setPitchWheel(meend::WHEEL_CENTRE);
		setModulationWheel(0.0);
		divergence = false;
		for (int m = 0; m < NUM_MODULES; ++m)
			blockModulePeakL[m] = blockModulePeakR[m] = 0.0f;
		blockPeakL = blockPeakR = 0.0f;
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			modulePeaksL[m].store(0.0f);
			modulePeaksR[m].store(0.0f);
			for (auto &note : roomNotes[m])
				note.store(0.0f, std::memory_order_relaxed);
		}
		masterPeakL.store(0.0f);
		masterPeakR.store(0.0f);
		light.reset();
	}

	void Engine::configureRooms()
	{
		room.applyConfig(model.room);
		room.keyRenderer().configure(model.roomKeys);
		for (int m = 0; m < NUM_MODULES; ++m)
			if (stemRooms[m])
			{
				stemRooms[m]->applyConfig(model.room, model.modules[m].stemInRoom);
				stemRooms[m]->keyRenderer().configure(model.roomKeys, model.modules[m].stemInRoom);
			}
	}

	bool Engine::updateModel(const Model &m)
	{
		if (m.solvedSampleRate != sampleRate)
			return false;

		unsigned replaced = 0;
		for (int i = 0; i < NUM_MODULES; ++i)
			if (model.modules[i].replacedBy(m.modules[i]))
				replaced |= 1u << i;
		const bool quiet = silent();
		model = m;
		for (int i = 0; i < NUM_MODULES; ++i)
			levels[i] = m.modules[i].outMix;
		configureBridges();
		configureRooms();

		for (auto *keys : played)
			keys->update(m, sampleRate, replaced);
		if (quiet)
			landFaders();
		if (sequencerVoice.isActive())
			sequencerVoice.updateLiveParams(m, sampleRate);
		for (int i = 0; i < AUTO_WIRES; ++i)
			if (tanpuraVoices[i].isActive())
				tanpuraVoices[i].updateLiveParams(m, sampleRate);
		for (int i = 0; i < NUM_MODULES; ++i)
			if (!m.modules[i].autoTanpura)
				nextStroke[i] = countdown[i] = 0;
		return true;
	}

	void Engine::setLevels(const MixLevels &moved)
	{
		if (moved.rank < model.rank)
			return;
		std::copy_n(moved.modules, NUM_MODULES, levels);
		model.masterLevel = moved.master;
		if (silent())
			landFaders();
	}

	bool Engine::silent() const
	{
		if (soundingNotes() > 0 || sequencerVoice.isActive())
			return false;
		for (int i = 0; i < NUM_MODULES; ++i)
			if (model.noteMaps[i].board() && !rigs[i].resting())
				return false;
		return true;
	}

	void Engine::landFaders()
	{
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			faders[i].snap(levels[i]);
			bodyShare[i] = model.noteMaps[i].listen;
		}
		master.snap(masterTarget());
	}

	double Engine::masterTarget() const { return std::pow(10.0, model.masterLevel / DB_PER_AMPLITUDE_DECADE) * model.masterAutoGain; }

	// The sequencer has its own voice: it never steals a played note, and each track only excites its module
	// while the four bodies keep ringing and singing together.
	void Engine::triggerSequencerModule(int moduleIdx, int noteNum, float velocity, const StepTouch &touch)
	{
		if (!acceptsStep(moduleIdx) || !sings(moduleIdx, noteNum))
			return;
		triggerTrack(sequencerVoice, LINE_SLOT, moduleIdx, noteNum, velocity, touch, false);
	}

	void Engine::strikeSequencerModule(int moduleIdx, int noteNum, float velocity)
	{
		if (acceptsStep(moduleIdx))
			playGestures(noteNum, std::clamp<double>(velocity, 0.0, 1.0), 1u << moduleIdx);
	}

	void Engine::pressSequencerKey(int moduleIdx, int noteNum, float velocity)
	{
		if (acceptsStep(moduleIdx))
			openVoice(trackVoices.attack(model, noteNum, std::clamp<double>(velocity, 0.0, 1.0), sampleRate, 1u << moduleIdx));
	}

	void Engine::releaseSequencerKey(int moduleIdx, int noteNum) { trackVoices.releaseKey(model, noteNum, pedals, 1u << moduleIdx); }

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
		voice.triggerModule(moduleIdx, noteNum, static_cast<double>(velocity), model, sampleRate, touch);
		eachRoom([&](RoomDSP &r) { r.keyRenderer().attack(slot, moduleIdx); });
	}

	void Engine::glideSequencerModule(int moduleIdx, int noteNum, float velocity, const StepTouch &touch)
	{
		if (!acceptsStep(moduleIdx) || !sings(moduleIdx, noteNum))
			return;
		if (!sequencerVoice.isActive() || !sequencerVoice.glideModule(model, moduleIdx, noteNum, touch))
			triggerSequencerModule(moduleIdx, noteNum, velocity, touch);
	}

	void Engine::releaseSequencerModule(int moduleIdx)
	{
		if (sequencerVoice.isActive())
		{
			sequencerVoice.releaseModule(moduleIdx);
			sequencerVoice.applyPedal(pedals);
		}
	}

	void Engine::playGestures(int note, double strength, unsigned modules)
	{
		for (int i = 0; i < NUM_MODULES; ++i)
			if (const int action = (modules >> i & 1u) != 0 ? model.noteMaps[i].gesture(note) : 0)
			{
				rigs[i].wake();
				drones[i].strike(action, strength);
				sympatheticWires[i].pluck(action, strength);
			}
	}

	void Engine::ask(int module, int note, float velocity, const StepTouch &touch)
	{
		if (note < MIDI_NOTE_MIN || note > MIDI_NOTE_MAX)
			return;
		const auto strength = std::clamp<double>(velocity, 0.0, 1.0);
		if (!touch.onBody)
			playGestures(note, strength, 1u << module);
		openVoice(voices.attack(model, note, strength, sampleRate, 1u << module, touch.onBody ? KeyboardVoices::Stroke::Direct : KeyboardVoices::Stroke::Asked));
		voices.touchKey(module, note, touch);
	}

	void Engine::leave(int module, int note) { voices.releaseKey(model, note, pedals, 1u << module); }

	void Engine::noteOn(int note, float velocity, unsigned modules)
	{
		if (note < MIDI_NOTE_MIN || note > MIDI_NOTE_MAX)
			return;
		const auto strength = std::clamp<double>(velocity, 0.0, 1.0);
		unsigned now = 0;
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			const auto &module = model.modules[m];
			if (module.hearsKey(note))
				playGestures(note, strength, modules & 1u << m);
			const double wait = module.noteDelay * (module.softerIsLater ? 1.0 - strength : 1.0);
			if ((modules >> m & 1u) != 0 && !delays.press(m, note, velocity, std::llround(wait * sampleRate)))
				now |= 1u << m;
		}
		if (now != 0)
			openVoice(voices.attack(model, note, velocity, sampleRate, now));
	}

	void Engine::playDelayedKeys()
	{
		DelayedKey event;
		while (delays.pop(event))
			if (event.press)
				openVoice(voices.attack(model, event.key, event.velocity, sampleRate, 1u << event.module, KeyboardVoices::Stroke::Late));
			else
				liftKey(event.key, event.velocity, 1u << event.module);
		delays.advance();
	}

	void Engine::liftKey(int note, float velocity, unsigned modules)
	{
		if (voices.releaseKey(model, note, pedals, modules))
			openVoice(voices.attackOnRelease(model, note, velocity, sampleRate, pedals, modules));
	}

	void Engine::openVoice(int slot)
	{
		if (slot < 0)
			return;
		for (int m = 0; m < NUM_MODULES; ++m)
			eachRoom([&](RoomDSP &r) { r.keyRenderer().attack(slot, m); });
		voiceCompressors[slot].reset();
	}

	void Engine::noteOff(int note, float velocity, unsigned modules)
	{
		if (note < MIDI_NOTE_MIN || note > MIDI_NOTE_MAX)
			return;
		unsigned now = 0;
		for (int m = 0; m < NUM_MODULES; ++m)
			if ((modules >> m & 1u) != 0 && !delays.lift(m, note, velocity))
				now |= 1u << m;
		if (now != 0)
			liftKey(note, velocity, now);
	}

	void Engine::setPressure(double amount, unsigned modules)
	{
		voices.applyPressure(std::clamp(amount, 0.0, 1.0), modules);
	}

	void Engine::setKeyPressure(int note, double amount, unsigned modules)
	{
		voices.applyKeyPressure(note, std::clamp(amount, 0.0, 1.0), modules);
	}

	void Engine::setSustainPedal(bool down, unsigned modules)
	{
		setPedalValue(down ? damper::FULL : 0, modules);
	}

	void Engine::setPitchWheel(int value, unsigned modules)
	{
		const double travel = value - meend::WHEEL_CENTRE;
		voices.applyWheel(travel / (travel > 0.0 ? meend::WHEEL_TOP - meend::WHEEL_CENTRE : meend::WHEEL_CENTRE), modules); // keyboard notes only: the sequencer is not under the player's fingers
	}

	void Engine::setModulationWheel(double depth, unsigned modules)
	{
		voices.applyVibrato(std::clamp(depth, 0.0, 1.0), modules);
	}

	void Engine::restHands(unsigned modules)
	{
		setPitchWheel(meend::WHEEL_CENTRE, modules);
		setModulationWheel(0.0, modules);
		setPressure(0.0, modules);
		setPedalValue(0, modules);
	}

	void Engine::setPedalValue(int value, unsigned modules)
	{
		const double lift = static_cast<double>(std::clamp(value, 0, damper::FULL)) / damper::FULL;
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
		blockTransport = transport;
		followDrones();
		// Keep tempo-synced modulation moving for live notes while the sequencer is stopped.
		if (!transport.playing)
			blockTransport.ppq = nextLfoPpq;
		for (int m = 0; m < NUM_MODULES; ++m)
			blockPower[m] = blockModulePeakL[m] = blockModulePeakR[m] = 0.0f;
		blockPeakL = blockPeakR = 0.0f;
		blockSamples = 0;
	}

	void Engine::shine()
	{
		for (light.advance(blockSamples, blockPower); light.due(); light.step())
		{
			if (light.slot() < RENDER_VOICES)
			{
				const int stroke = light.slot() - AUTO_SLOT;
				voiceAt(light.slot()).shine(light.picture(), model, stroke >= 0 ? courses::TANPURA_ORDER[stroke] : -1);
				continue;
			}
			for (int m = 0; m < NUM_MODULES; ++m)
			{
				auto &module = light.picture().modules[static_cast<std::size_t>(m)];
				auto path = model.noteMaps[m].path(1.0);
				if (!rigs[m].resting())
					drones[m].shine(module, path);
				path.taken = tarabLevel[m]; // the wires under the strings have their own pickup
				sympatheticWires[m].shine(module, path);
			}
		}
	}

	void Engine::endBlock()
	{
		for (auto *keys : played)
			keys->collect();
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			modulePeaksL[m].store(blockModulePeakL[m]);
			modulePeaksR[m].store(blockModulePeakR[m]);
			const Lungs *lungs = nullptr;
			for (int i = 0; i < RENDER_VOICES; ++i)
			{
				auto &voice = voiceAt(i);
				if (lungs == nullptr)
					lungs = voice.lungs(m);
				if (const unsigned strokes = voice.takeStrokes(m))
					struckKeys[m].fetch_or(strokes, std::memory_order_relaxed);
				const unsigned attacks = voice.takeAttacks(m);
				if (model.modules[m].geom != GEOM_OFF) // a module that is off sounds nothing, though its track plays
					light.struck(m, attacks);
				const bool playing = model.modules[m].geom != GEOM_OFF && voice.holdsModule(m);
				roomNotes[m][i].store(playing ? static_cast<float>(voice.getModuleNote(m) + 1.0) : 0.0f, std::memory_order_relaxed);
			}
			moduleAir[m].store(lungs != nullptr ? static_cast<float>(lungs->air()) : -1.0f, std::memory_order_relaxed);
			moduleInhales[m].store(lungs != nullptr && lungs->inhaling(), std::memory_order_relaxed);
		}
		masterPeakL.store(blockPeakL);
		masterPeakR.store(blockPeakR);
		shine();
	}

	void Engine::mixVoice(ModularVoice &v, int index, ModuleSignals &modules,
					  double transportPpq, double bpm, double masterGain, double keyGain)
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
			voiceLeft += v.getModuleOutputLeft(m) * gates[m].current();
			voiceRight += v.getModuleOutputRight(m) * gates[m].current();
		}
		const double voiceGain = compressor.gainFor(voiceLeft * masterGain, voiceRight * masterGain);
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			const double gain = voiceGain * gates[m].current() * (1.0 - solo[m]) * (1.0 - tarabSolo[m]) * (1.0 - bodyShare[m]);
			const double mono = v.getModuleOutput(m) * gain;
			const double left = v.getModuleOutputLeft(m) * gain, right = v.getModuleOutputRight(m) * gain;
			modules.source[m] += mono;
			modules.left[m] += left;
			modules.right[m] += right;
			if (roomPrepared && keyGain > 0.0 && model.modules[m].geom != GEOM_OFF)
				room.keyRenderer().emit(index, m, v.getModuleNote(m), mono * keyGain, left * keyGain, right * keyGain);
			if (stemRooms[m] && stemKeyMix[m] > 0.0 && model.modules[m].geom != GEOM_OFF)
				stemRooms[m]->keyRenderer().emit(index, m, v.getModuleNote(m), mono * stemKeyMix[m], left * stemKeyMix[m], right * stemKeyMix[m]);
		}
	}

	// Safety net behind the modules' own: a value that is not finite never stays in the room or the output stage,
	// it costs one silent sample instead of silencing the plugin for good.
	void Engine::silenceIfBroken(OutputStage &stage, RoomDSP *feedingRoom, double &left, double &right)
	{
		if (std::isfinite(left) && std::isfinite(right))
			return;
		stage.reset();
		if (feedingRoom != nullptr)
			feedingRoom->reset();
		left = right = 0.0;
	}

	// A diverged module has been silenced in its voice, but the room and the output stages still hold what it fed
	// them before reaching the limit: cleared at once, the other modules sound again instead of being ducked.
	void Engine::clearAfterDivergence()
	{
		for (int i = 0; i < NUM_MODULES; ++i)
			drones[i].configure(model.modules[i], model.noteMaps[i], sampleRate, true);
		for (auto &filter : lid)
			filter.reset();
		for (auto &bridge : bridges)
			bridge.reset();
		for (auto &strings : freeStrings)
			strings.reset();
		for (auto &wires : sympatheticWires)
			wires.reset();
		eachRoom([](RoomDSP &r) { r.reset(); });
		output.reset();
		for (auto &stem : stemOutputs)
			stem.reset();
		divergence = false;
	}

	void Engine::renderRange(juce::AudioBuffer<float> &buffer, int startSample, int numSamples)
	{
		OutputBuses buses;
		buses.mainLeft = buffer.getWritePointer(0);
		buses.mainRight = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : nullptr;
		renderRange(buses, startSample, numSamples);
	}

	void Engine::configureBridges()
	{
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			const auto &module = model.modules[i];
			PanLaw::gains(module.pan, boardLeft[i], boardRight[i]);
			rigs[i].wake();
			if (!model.noteMaps[i].pianoKeys)
				lid[i].reset();
			bridges[i].configure(model.noteMaps[i].board(), sampleRate);
			freeStrings[i].configure(model.noteMaps[i].pianoKeys, sampleRate, model.modules[i].shape);
			sympatheticWires[i].configure(model.noteMaps[i].tarab, sampleRate);
			drones[i].configure(module, model.noteMaps[i], sampleRate);
		}
	}

	void Engine::exchangeBridgeMotion()
	{
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			if (!model.noteMaps[i].board())
			{
				solo[i] = tarabSolo[i] = tarabLevel[i] = bodyShare[i] = 0.0;
				continue;
			}
			bodyShare[i] += PICKUP_SMOOTHING * (model.noteMaps[i].listen - bodyShare[i]);
			const auto &plan = model.noteMaps[i].tarab;
			tarabSolo[i] += PICKUP_SMOOTHING * (static_cast<double>(plan.solo) - tarabSolo[i]);
			tarabLevel[i] += PICKUP_SMOOTHING * (plan.level - tarabLevel[i]);
			const bool piano = model.noteMaps[i].pianoKeys != nullptr;
			solo[i] += PICKUP_SMOOTHING * (static_cast<double>(piano && model.modules[i].boardSolo) - solo[i]);
			auto &bridge = bridges[i];
			auto &strings = freeStrings[i];
			bool attached = false;
			auto attach = [&](ModularVoice &voice)
			{
				if (!voice.onBridge(i, pedals[static_cast<std::size_t>(i)], model.noteMaps[i].bodied()))
					return;
				attached = true;
				auto &bank = voice.body(i);
				if (piano)
					strings.occupy(bank);
				bridge.connect(bank);
			};
			for (auto *keys : played)
				for (int slot : *keys)
					attach((*keys)[slot]);
			attach(sequencerVoice);
			for (int k = 0; k < AUTO_WIRES; ++k)
				attach(tanpuraVoices[k]);
			if (attached)
				rigs[i].wake();
			else if (rigs[i].resting())
				continue;
			drones[i].connect(bridge);
			auto &wires = sympatheticWires[i];
			bridge.tick(piano ? &strings : nullptr, pedals[static_cast<std::size_t>(i)] == 1.0, wires.enabled() ? &wires : nullptr);
		}
	}

	void Engine::renderStem(int m, const ModuleSignals &played, const ModuleSignals &board, double headroomGain, double levelGain,
							double &left, double &right)
	{
		// What the keys do not place themselves, like the main mix.
		const double manualGain = headroomGain - stemKeyMix[m];
		ModuleSignals alone;
		alone.source[m] = played.source[m] * manualGain + board.source[m] * headroomGain;
		alone.left[m] = played.left[m] * manualGain + board.left[m] * headroomGain;
		alone.right[m] = played.right[m] * manualGain + board.right[m] * headroomGain;
		stemRooms[m]->process(alone, left, right);
		left *= levelGain;
		right *= levelGain;
	}

	void Engine::renderRange(const OutputBuses &buses, int startSample, int numSamples)
	{
		auto *left = buses.mainLeft + startSample;
		auto *right = buses.mainRight != nullptr ? buses.mainRight + startSample : nullptr;
		const double headroomGain = std::pow(10.0, MASTER_HEADROOM_DB / DB_PER_AMPLITUDE_DECADE);
		const double levelTarget = masterTarget();
		const double ppqPerSample = blockTransport.bpm > 0.0 && sampleRate > 0.0
			? blockTransport.bpm / (SECONDS_PER_MINUTE * sampleRate)
			: 0.0;
		nextLfoPpq = blockTransport.ppq + static_cast<double>(startSample + numSamples) * ppqPerSample;
		blockSamples += numSamples;

		for (int i = 0; i < numSamples; ++i)
		{
			const double transportPpq = blockTransport.ppq + static_cast<double>(startSample + i) * ppqPerSample;
			ModuleSignals modules;
			playDelayedKeys();
			for (int m = 0; m < NUM_MODULES; ++m)
			{
				gates[m].toward(gateTarget(m), mixer::GATE_SMOOTHING);
				model.modules[m].outMix = faders[m].toward(levels[m], mixer::GATE_SMOOTHING);
			}
			const double levelGain = master.toward(levelTarget, mixer::GATE_SMOOTHING);
			const double masterGain = headroomGain * levelGain, unmastered = 1.0 / (levelGain * levelGain);
			if (droning != 0)
				tickTanpura();
			exchangeBridgeMotion();
			const double keyMix = room.keyRenderer().beginSample();
			const double keyGain = headroomGain * keyMix;
			for (int m = 0; m < NUM_MODULES; ++m)
				stemKeyMix[m] = stemRooms[m] ? headroomGain * stemRooms[m]->keyRenderer().beginSample() : 0.0;
			for (auto *keys : played)
				for (int voice : *keys)
					mixVoice((*keys)[voice], voice, modules, transportPpq, blockTransport.bpm, masterGain, keyGain);
			mixVoice(sequencerVoice, LINE_SLOT, modules, transportPpq, blockTransport.bpm, masterGain, keyGain);
			for (int k = 0; k < AUTO_WIRES; ++k)
				if (tanpuraVoices[k].isActive())
					mixVoice(tanpuraVoices[k], AUTO_SLOT + k, modules, transportPpq, blockTransport.bpm, masterGain, keyGain);
			if (divergence)
				clearAfterDivergence();

			// The soundboard is a single fixed source even in key distance mode.
			ModuleSignals boardSignal;
			for (int m = 0; m < NUM_MODULES; ++m)
			{
				if (!model.noteMaps[m].board() && !model.noteMaps[m].chikari.enabled)
					continue;
				if (rigs[m].resting())
					continue;
				const auto &module = model.modules[m];
				const auto &map = model.noteMaps[m];
				const double pressure = bridges[m].pressure();
				const double emitted = map.bodied() ? pressure * bodyShare[m] * body::MICROPHONE_GAIN : map.pianoKeys ? lid[m].tick(pressure, map) * module.shape : pressure;
				const double pickup = sympatheticWires[m].sample() * tarabLevel[m];
				const double direct = drones[m].tick() * (1.0 - bodyShare[m]);
				rigs[m].observe(std::max({std::abs(emitted / board::REFERENCE_PRESSURE), std::abs(direct),
					std::abs(sympatheticWires[m].sample())}), SILENCE_THRESHOLD);
				const double signal = ((1.0 - tarabSolo[m]) * (emitted / board::REFERENCE_PRESSURE + direct) + pickup) * module.outMix * gates[m].current();
				if (!(std::abs(signal) < MODULE_DIVERGENCE_LIMIT))
				{
					lid[m].reset();
					bridges[m].reset();
					freeStrings[m].reset();
					sympatheticWires[m].reset();
					drones[m].configure(module, map, sampleRate, true);
					continue;
				}
				boardSignal.source[m] = signal;
				boardSignal.left[m] = signal * boardLeft[m];
				boardSignal.right[m] = signal * boardRight[m];
			}

			// Each module at the level it brings to the output: what its meter shows and its stem receives.
			for (int m = 0; m < NUM_MODULES; ++m)
			{
				const double atOutputL = (modules.left[m] + boardSignal.left[m]) * masterGain;
				const double atOutputR = (modules.right[m] + boardSignal.right[m]) * masterGain;
				blockModulePeakL[m] = std::max(blockModulePeakL[m], static_cast<float>(std::abs(atOutputL)));
				blockModulePeakR[m] = std::max(blockModulePeakR[m], static_cast<float>(std::abs(atOutputR)));
				blockPower[m] += (atOutputL * atOutputL + atOutputR * atOutputR) * unmastered;
				if (!buses.hasStem(m))
					continue;
				double stemL, stemR;
				if (stemRooms[m])
					renderStem(m, modules, boardSignal, headroomGain, levelGain, stemL, stemR);
				else
				{
					stemL = atOutputL;
					stemR = atOutputR;
				}
				stemOutputs[m].process(stemL, stemR, stemL, stemR);
				silenceIfBroken(stemOutputs[m], stemRooms[m].get(), stemL, stemR);
				buses.moduleLeft[m][startSample + i] = static_cast<float>(stemL);
				if (buses.moduleRight[m] != nullptr)
					buses.moduleRight[m][startSample + i] = static_cast<float>(stemR);
			}

			const double manualGain = headroomGain * (1.0 - keyMix);
			for (int m = 0; m < NUM_MODULES; ++m)
			{
				modules.source[m] = modules.source[m] * manualGain + boardSignal.source[m] * headroomGain;
				modules.left[m] = modules.left[m] * manualGain + boardSignal.left[m] * headroomGain;
				modules.right[m] = modules.right[m] * manualGain + boardSignal.right[m] * headroomGain;
			}
			double l, r;
			room.process(modules, l, r);

			double outL, outR;
			output.process(l * levelGain, r * levelGain, outL, outR);
			silenceIfBroken(output, &room, outL, outR);

			left[i] = static_cast<float>(outL);
			if (right)
				right[i] = static_cast<float>(outR);

			blockPeakL = std::max(blockPeakL, std::abs(left[i]));
			blockPeakR = std::max(blockPeakR, std::abs(right ? right[i] : left[i]));
		}
	}
}
