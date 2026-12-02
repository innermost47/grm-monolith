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
		output.prepare(sr);
	}

	bool Engine::updateModel(const Model &m)
	{
		if (m.solvedSampleRate != sampleRate)
			return false;

		model = m;
		room.applyConfig(m.room);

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
	void Engine::triggerSequencerModule(int moduleIdx, int noteNum, float velocity)
	{
		if (!sequencerVoice.isActive())
			sequencerVoice.arm(model, sampleRate);
		sequencerVoice.triggerModule(moduleIdx, noteNum, static_cast<double>(velocity), model, sampleRate);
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
		int oldest = -1;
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
				continue;
			++sounding;
			if (oldest < 0 || v.getAge() > voices[oldest].getAge())
				oldest = i;
		}

		if (sounding >= MAX_VOICES && oldest >= 0)
			voices[oldest].fadeOut(sampleRate);
		if (freeVoice < 0)
			freeVoice = oldest >= 0 ? oldest : 0;

		voices[freeVoice].start(model, note, static_cast<double>(velocity), sampleRate);
	}

	void Engine::noteOff(int note)
	{
		for (auto &v : voices)
		{
			if (v.isActive() && !v.isFading() && v.getNote() == note)
				v.release();
		}
	}

	void Engine::render(juce::AudioBuffer<float> &buffer)
	{
		beginBlock();
		renderRange(buffer, 0, buffer.getNumSamples());
		endBlock();
	}

	void Engine::beginBlock()
	{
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
		}
		masterPeakL.store(blockPeakL);
		masterPeakR.store(blockPeakR);
	}

	void Engine::mixVoice(ModularVoice &v, double &left, double &right)
	{
		if (!v.isActive())
			return;

		const auto out = v.tick(model);
		left += out.left;
		right += out.right;
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			blockModulePeakL[m] = std::max(blockModulePeakL[m], static_cast<float>(std::abs(v.getModuleOutputLeft(m))));
			blockModulePeakR[m] = std::max(blockModulePeakR[m], static_cast<float>(std::abs(v.getModuleOutputRight(m))));
		}
	}

	void Engine::renderRange(juce::AudioBuffer<float> &buffer, int startSample, int numSamples)
	{
		auto *left = buffer.getWritePointer(0, startSample);
		auto *right = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1, startSample) : nullptr;
		const double masterGain = std::pow(10.0, (model.masterLevel + MASTER_HEADROOM_DB) / DB_PER_AMPLITUDE_DECADE) * model.masterAutoGain;

		for (int i = 0; i < numSamples; ++i)
		{
			double dryL = 0.0, dryR = 0.0;
			for (auto &v : voices)
				mixVoice(v, dryL, dryR);
			mixVoice(sequencerVoice, dryL, dryR);

			double l, r;
			room.process(dryL, dryR, l, r);

			double outL, outR;
			output.process(l * masterGain, r * masterGain, outL, outR);

			left[i] = static_cast<float>(outL);
			if (right)
				right[i] = static_cast<float>(outR);

			blockPeakL = std::max(blockPeakL, std::abs(left[i]));
			blockPeakR = std::max(blockPeakR, std::abs(right ? right[i] : left[i]));
		}
	}
}
