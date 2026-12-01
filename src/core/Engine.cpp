// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/Engine.h"
#include <algorithm>
#include <cmath>
#include "core/PanLaw.h"

namespace instrument
{
	void Engine::prepare(double sr, int)
	{
		sampleRate = sr;
		room.prepare(sr);
		smoothGain = 1.0;
	}

	void Engine::updateModel(const Model &m)
	{
		model = m;
		room.applyConfig(m.room);

		for (auto &v : voices)
		{
			if (v.isActive())
				v.updateLiveParams(m, sampleRate);
		}
	}

	void Engine::triggerSequencerModule(int moduleIdx, int exciterType, int noteNum, float velocity)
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

		voices[targetVoice].triggerModule(moduleIdx, exciterType, noteNum, static_cast<double>(velocity), model, sampleRate);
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
		auto *left = buffer.getWritePointer(0);
		auto *right = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : nullptr;
		const int frames = buffer.getNumSamples();

		double masterGain = std::pow(10.0, model.masterLevel / DB_PER_AMPLITUDE_DECADE) * model.masterAutoGain;

		const double attack = 1.0 - std::exp(-1.0 / (LIMITER_ATTACK_SECONDS * sampleRate));
		const double release = 1.0 - std::exp(-1.0 / (LIMITER_RELEASE_SECONDS * sampleRate));
		const double softClipNorm = std::tanh(SOFT_CLIP_DRIVE);

		float meterGainL[NUM_MODULES], meterGainR[NUM_MODULES];
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			double gainL, gainR;
			PanLaw::gains(model.modules[m].pan, gainL, gainR);
			meterGainL[m] = static_cast<float>(gainL);
			meterGainR[m] = static_cast<float>(gainR);
		}

		float maxModL[NUM_MODULES] = {0.0f, 0.0f, 0.0f, 0.0f};
		float maxModR[NUM_MODULES] = {0.0f, 0.0f, 0.0f, 0.0f};
		float maxL = 0.0f, maxR = 0.0f;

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
					float sig = static_cast<float>(std::abs(v.getModuleOutput(m)));
					maxModL[m] = std::max(maxModL[m], sig * meterGainL[m]);
					maxModR[m] = std::max(maxModR[m], sig * meterGainR[m]);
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

		for (int m = 0; m < NUM_MODULES; ++m)
		{
			modulePeaksL[m].store(maxModL[m]);
			modulePeaksR[m].store(maxModR[m]);
		}
		masterPeakL.store(maxL);
		masterPeakR.store(maxR);
	}
}
