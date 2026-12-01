// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <atomic>
#include <juce_audio_basics/juce_audio_basics.h>
#include "core/CoreConstants.hpp"
#include "core/ModularVoice.h"
#include "core/RoomDSP.h"
#include "models/Model.hpp"

namespace instrument
{
	// Real-time audio engine: voice allocation, mixing, room and master stage.
	class Engine
	{
	public:
		void prepare(double sampleRate, int samplesPerBlock);
		// Applies a solved model. Models solved for another sample rate are rejected (returns false).
		bool updateModel(const Model &model);
		void triggerSequencerModule(int moduleIdx, int exciterType, int noteNum, float velocity);
		void noteOn(int note, float velocity);
		void noteOff(int note);
		void render(juce::AudioBuffer<float> &buffer);

		float getModulePeakL(int i) const { return (i >= 0 && i < NUM_MODULES) ? modulePeaksL[i].load() : 0.0f; }
		float getModulePeakR(int i) const { return (i >= 0 && i < NUM_MODULES) ? modulePeaksR[i].load() : 0.0f; }
		float getMasterPeakL() const { return masterPeakL.load(); }
		float getMasterPeakR() const { return masterPeakR.load(); }

	private:
		double sampleRate = 48000.0;
		Model model;
		ModularVoice voices[MAX_VOICES];
		RoomDSP room;
		double smoothGain = 1.0;

		std::atomic<float> modulePeaksL[NUM_MODULES]{0.0f, 0.0f, 0.0f, 0.0f};
		std::atomic<float> modulePeaksR[NUM_MODULES]{0.0f, 0.0f, 0.0f, 0.0f};
		std::atomic<float> masterPeakL{0.0f};
		std::atomic<float> masterPeakR{0.0f};
	};
}
