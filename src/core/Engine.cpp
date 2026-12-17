// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/Engine.h"
#include <algorithm>
#include <cmath>

namespace instrument
{
	void Engine::prepare(double sr, int)
	{
		sampleRate = sr;
		room.prepare(sr);
		room.keyRenderer().configure(model.roomKeys);
		output.prepare(sr);
		for (auto &stem : stemOutputs)
			stem.prepare(sr);
		for (auto &compressor : voiceCompressors)
			compressor.prepare(sr);
		roomPrepared = true;
	}

	void Engine::reset()
	{
		for (auto &voice : voices)
			voice.reset();
		sequencerVoice.reset();
		for (auto &compressor : voiceCompressors)
			compressor.reset();
		if (roomPrepared)
			room.reset();
		output.reset();
		for (auto &stem : stemOutputs)
			stem.reset();
		blockTransport = {};
		nextLfoPpq = 0.0;
		sustainPedalDown = false;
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
	}

	bool Engine::updateModel(const Model &m)
	{
		if (m.solvedSampleRate != sampleRate)
			return false;

		model = m;
		room.applyConfig(m.room);
		room.keyRenderer().configure(m.roomKeys);

		for (auto &v : voices)
		{
			if (v.isActive())
				v.updateLiveParams(m, sampleRate);
		}
		if (sequencerVoice.isActive())
			sequencerVoice.updateLiveParams(m, sampleRate);
		return true;
	}

	// The sequencer has its own voice: it never steals a played note, and each track only excites its module
	// while the four bodies keep ringing and singing together.
	void Engine::triggerSequencerModule(int moduleIdx, int noteNum, float velocity, float strikeZone, float hardness)
	{
		if (!sequencerVoice.isActive())
		{
			voiceCompressors[VOICE_POOL_SIZE].reset();
			sequencerVoice.arm(model, sampleRate);
		}
		sequencerVoice.triggerModule(moduleIdx, noteNum, static_cast<double>(velocity), model, sampleRate, strikeZone, hardness);
		if (moduleIdx >= 0 && moduleIdx < NUM_MODULES)
			room.keyRenderer().attack(VOICE_POOL_SIZE, moduleIdx);
	}

	void Engine::glideSequencerModule(int moduleIdx, int noteNum, float velocity, float strikeZone, float hardness)
	{
		if (!sequencerVoice.isActive() || !sequencerVoice.glideModule(moduleIdx, noteNum, strikeZone, hardness))
			triggerSequencerModule(moduleIdx, noteNum, velocity, strikeZone, hardness);
	}

	void Engine::releaseSequencerModule(int moduleIdx)
	{
		if (sequencerVoice.isActive())
			sequencerVoice.releaseModule(moduleIdx);
	}

	// Polyphony is MAX_VOICES; the pool holds a few more so a stolen voice can fade out instead of clicking.
	void Engine::noteOn(int note, float velocity)
	{
		int sounding = 0;
		int oldestReleased = -1;
		int oldestHeld = -1;
		int oldestFading = -1;
		int freeVoice = -1;
		for (int i = 0; i < VOICE_POOL_SIZE; ++i)
		{
			const auto &v = voices[i];
			if (!v.isActive())
			{
				if (freeVoice < 0)
					freeVoice = i;
				continue;
			}
			if (v.isFading())
			{
				if (oldestFading < 0 || v.getAge() > voices[oldestFading].getAge())
					oldestFading = i;
				continue;
			}
			++sounding;
			int &candidate = v.isKeyDown() ? oldestHeld : oldestReleased;
			if (candidate < 0 || v.getAge() > voices[candidate].getAge())
				candidate = i;
		}

		const int oldest = oldestReleased >= 0 ? oldestReleased : oldestHeld;
		if (sounding >= MAX_VOICES && oldest >= 0)
			voices[oldest].fadeOut(sampleRate);
		if (freeVoice < 0)
			freeVoice = oldestFading >= 0 ? oldestFading : (oldest >= 0 ? oldest : 0);

		voices[freeVoice].start(model, note, static_cast<double>(velocity), sampleRate);
		for (int m = 0; m < NUM_MODULES; ++m)
			room.keyRenderer().attack(freeVoice, m);
		voiceCompressors[freeVoice].reset();
	}

	void Engine::noteOff(int note)
	{
		for (auto &v : voices)
		{
			if (v.isActive() && !v.isFading() && v.getNote() == note && v.isKeyDown())
			{
				if (sustainPedalDown)
					v.sustainRelease();
				else
					v.release();
			}
		}
	}

	void Engine::setSustainPedal(bool down)
	{
		if (sustainPedalDown && !down)
			for (auto &v : voices)
				if (v.isActive() && !v.isFading() && v.isSustainedByPedal())
					v.release();
		sustainPedalDown = down;
	}

	void Engine::render(juce::AudioBuffer<float> &buffer)
	{
		beginBlock();
		renderRange(buffer, 0, buffer.getNumSamples());
		endBlock();
	}

	void Engine::beginBlock(const TransportState &transport)
	{
		blockTransport = transport;
		// Keep tempo-synced modulation moving for live notes while the sequencer is stopped.
		if (!transport.playing)
			blockTransport.ppq = nextLfoPpq;
		for (int m = 0; m < NUM_MODULES; ++m)
			blockModulePeakL[m] = blockModulePeakR[m] = 0.0f;
		blockPeakL = blockPeakR = 0.0f;
	}

	void Engine::endBlock()
	{
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			modulePeaksL[m].store(blockModulePeakL[m]);
			modulePeaksR[m].store(blockModulePeakR[m]);
			for (int i = 0; i <= VOICE_POOL_SIZE; ++i)
			{
				const auto &voice = i == VOICE_POOL_SIZE ? sequencerVoice : voices[i];
				const bool playing = model.roomKeys.enabled && model.modules[m].geom != GEOM_OFF && voice.holdsModule(m);
				roomNotes[m][i].store(playing ? static_cast<float>(voice.getModuleNote(m) + 1.0) : 0.0f, std::memory_order_relaxed);
			}
		}
		masterPeakL.store(blockPeakL);
		masterPeakR.store(blockPeakR);
	}

	void Engine::mixVoice(ModularVoice &v, int index, ModuleSignals &modules,
					  double transportPpq, double bpm, double masterGain, double keyGain)
	{
		if (!v.isActive())
			return;

		auto &compressor = voiceCompressors[index];
		v.tick(model, transportPpq, bpm);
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
			voiceLeft += v.getModuleOutputLeft(m);
			voiceRight += v.getModuleOutputRight(m);
		}
		const double voiceGain = compressor.gainFor(voiceLeft * masterGain, voiceRight * masterGain);
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			const double mono = v.getModuleOutput(m) * voiceGain;
			const double left = v.getModuleOutputLeft(m) * voiceGain, right = v.getModuleOutputRight(m) * voiceGain;
			modules.source[m] += mono;
			modules.left[m] += left;
			modules.right[m] += right;
			if (roomPrepared && keyGain > 0.0 && model.modules[m].geom != GEOM_OFF)
				room.keyRenderer().emit(index, m, v.getModuleNote(m), mono * keyGain, left * keyGain, right * keyGain);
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
		room.reset();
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

	void Engine::renderRange(const OutputBuses &buses, int startSample, int numSamples)
	{
		auto *left = buses.mainLeft + startSample;
		auto *right = buses.mainRight != nullptr ? buses.mainRight + startSample : nullptr;
		const double headroomGain = std::pow(10.0, MASTER_HEADROOM_DB / DB_PER_AMPLITUDE_DECADE);
		const double levelGain = std::pow(10.0, model.masterLevel / DB_PER_AMPLITUDE_DECADE) * model.masterAutoGain;
		const double masterGain = headroomGain * levelGain;
		const double ppqPerSample = blockTransport.bpm > 0.0 && sampleRate > 0.0
			? blockTransport.bpm / (SECONDS_PER_MINUTE * sampleRate)
			: 0.0;
		nextLfoPpq = blockTransport.ppq + static_cast<double>(startSample + numSamples) * ppqPerSample;

		for (int i = 0; i < numSamples; ++i)
		{
			const double transportPpq = blockTransport.ppq + static_cast<double>(startSample + i) * ppqPerSample;
			ModuleSignals modules;
			const double keyMix = room.keyRenderer().beginSample();
			const double keyGain = headroomGain * keyMix;
			for (int voice = 0; voice < VOICE_POOL_SIZE; ++voice)
				mixVoice(voices[voice], voice, modules, transportPpq, blockTransport.bpm, masterGain, keyGain);
			mixVoice(sequencerVoice, VOICE_POOL_SIZE, modules, transportPpq, blockTransport.bpm, masterGain, keyGain);
			if (divergence)
				clearAfterDivergence();

			// Each module at the level it brings to the output: what its meter shows and its stem receives.
			for (int m = 0; m < NUM_MODULES; ++m)
			{
				const double atOutputL = modules.left[m] * masterGain, atOutputR = modules.right[m] * masterGain;
				blockModulePeakL[m] = std::max(blockModulePeakL[m], static_cast<float>(std::abs(atOutputL)));
				blockModulePeakR[m] = std::max(blockModulePeakR[m], static_cast<float>(std::abs(atOutputR)));
				if (!buses.hasStem(m))
					continue;
				double stemL, stemR;
				stemOutputs[m].process(atOutputL, atOutputR, stemL, stemR);
				silenceIfBroken(stemOutputs[m], nullptr, stemL, stemR);
				buses.moduleLeft[m][startSample + i] = static_cast<float>(stemL);
				if (buses.moduleRight[m] != nullptr)
					buses.moduleRight[m][startSample + i] = static_cast<float>(stemR);
			}

			const double manualGain = headroomGain * (1.0 - keyMix);
			for (int m = 0; m < NUM_MODULES; ++m)
			{
				modules.source[m] *= manualGain;
				modules.left[m] *= manualGain;
				modules.right[m] *= manualGain;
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
