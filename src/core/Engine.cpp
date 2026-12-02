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
		smoothGain = 1.0;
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
		return true;
	}

	void Engine::triggerSequencerModule(int moduleIdx, int noteNum, float velocity)
	{
		int targetVoice = -1;
		for (int i = 0; i < MAX_VOICES; ++i)
		{
			if (voices[i].isActive())
			{
				targetVoice = i;
				break;
			}
		}

		if (targetVoice == -1)
		{
			targetVoice = 0;
			voices[0].start(model, noteNum, static_cast<double>(velocity), sampleRate);
		}

		voices[targetVoice].triggerModule(moduleIdx, noteNum, static_cast<double>(velocity), model, sampleRate);
	}

	void Engine::releaseSequencerModule(int moduleIdx)
	{
		for (auto &v : voices)
		{
			if (v.isActive())
				v.releaseModule(moduleIdx);
		}
	}

	void Engine::noteOn(int note, float velocity)
	{
		int chosen = 0;
		for (int i = 0; i < MAX_VOICES; ++i)
		{
			if (!voices[i].isActive())
			{
				chosen = i;
				break;
			}
			if (voices[i].getAge() > voices[chosen].getAge())
				chosen = i;
		}
		voices[chosen].start(model, note, (double)velocity, sampleRate);
	}

	void Engine::noteOff(int note)
	{
		for (auto &v : voices)
		{
			if (v.isActive() && v.getNote() == note)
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

	void Engine::renderRange(juce::AudioBuffer<float> &buffer, int startSample, int numSamples)
	{
		auto *left = buffer.getWritePointer(0, startSample);
		auto *right = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1, startSample) : nullptr;
		const int frames = numSamples;

		double masterGain = std::pow(10.0, model.masterLevel / DB_PER_AMPLITUDE_DECADE) * model.masterAutoGain;

		const double attack = 1.0 - std::exp(-1.0 / (LIMITER_ATTACK_SECONDS * sampleRate));
		const double release = 1.0 - std::exp(-1.0 / (LIMITER_RELEASE_SECONDS * sampleRate));
		const double softClipNorm = std::tanh(SOFT_CLIP_DRIVE);

		float *maxModL = blockModulePeakL;
		float *maxModR = blockModulePeakR;
		float &maxL = blockPeakL;
		float &maxR = blockPeakR;

		for (int i = 0; i < frames; ++i)
		{
			double s_left = 0.0;
			double s_right = 0.0;
			for (auto &v : voices)
			{
				if (!v.isActive())
					continue;

				auto out = v.tick(model);
				s_left += out.left;
				s_right += out.right;

				for (int m = 0; m < NUM_MODULES; ++m)
				{
					maxModL[m] = std::max(maxModL[m], static_cast<float>(std::abs(v.getModuleOutputLeft(m))));
					maxModR[m] = std::max(maxModR[m], static_cast<float>(std::abs(v.getModuleOutputRight(m))));
				}
			}

			double l, r;
			room.process(s_left, s_right, l, r);

			l *= masterGain;
			r *= masterGain;

			double currentPeak = std::max(std::fabs(l), std::fabs(r));
			double targetGain = (currentPeak > LIMITER_THRESHOLD) ? (LIMITER_THRESHOLD / currentPeak) : 1.0;

			double coeff = (targetGain < smoothGain) ? attack : release;
			smoothGain += coeff * (targetGain - smoothGain);

			double outL = l * smoothGain;
			double outR = r * smoothGain;

			float finalL = (float)(std::tanh(outL * SOFT_CLIP_DRIVE) / softClipNorm);
			float finalR = right ? (float)(std::tanh(outR * SOFT_CLIP_DRIVE) / softClipNorm) : finalL;

			left[i] = finalL;
			if (right)
				right[i] = finalR;

			maxL = std::max(maxL, std::abs(finalL));
			maxR = std::max(maxR, std::abs(finalR));
		}
	}
}
