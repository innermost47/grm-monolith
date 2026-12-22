// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <optional>
#include <unordered_map>
#include <juce_audio_processors/juce_audio_processors.h>
#include "core/LfoRouting.hpp"

namespace instrument
{
	// How the gestures of every module move their knobs, for the eye: each voice of the engine has its own phase, so the
	// window keeps a clock of its own and reads the same routing (LfoRouting). Message thread only.
	class GesturePreview
	{
	public:
		explicit GesturePreview(juce::AudioProcessorValueTreeState &state);

		void advance(double elapsedSeconds, double bpm, double barQuarters);

		// How far a gesture moves this parameter now, a share of its travel; nothing when none does.
		std::optional<float> amount(const juce::String &parameterId) const;
		// Where a gesture stands in its cycle (0 to 1), and what it gives (-1 to 1).
		double phase(int module, int slot) const { return phases[at(module, slot)]; }
		LfoParams settings(int module, int slot) const;
		// Whether this target is free for this gesture (one gesture a knob, no circle of gestures).
		bool available(int module, int slot, int target) const;

		static double wave(int shape, double phase); // -1 to 1, the shape alone
		static constexpr float SWING = 0.35f; // of a knob's travel at full depth

	private:
		struct Source
		{
			std::atomic<float> *wave, *target, *rate, *depth, *sync, *division, *triplet;
		};
		static std::size_t at(int module, int slot) { return static_cast<std::size_t>(module * LFOS_PER_MODULE + slot); }
		LfoRouting::Settings settingsOf(int module) const;

		std::array<Source, NUM_MODULES * LFOS_PER_MODULE> sources;
		std::array<LfoRouting::Oscillators, NUM_MODULES> oscillators;
		std::array<double, NUM_MODULES * LFOS_PER_MODULE> phases{};
		std::unordered_map<std::string, float> amounts;
		double beats = 0.0, bar = 4.0;
	};
}
