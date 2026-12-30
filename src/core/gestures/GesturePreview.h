// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <optional>
#include <unordered_map>
#include <juce_audio_processors/juce_audio_processors.h>
#include "core/gestures/GesturePlayer.h"
#include "core/gestures/GestureRouting.h"

namespace instrument
{
	// How the gestures of every module move the knobs, for the eye: each voice of the engine has its own phase, so the
	// window keeps a clock of its own and reads the same routing. Message thread only.
	class GesturePreview
	{
	public:
		explicit GesturePreview(juce::AudioProcessorValueTreeState &state);

		void advance(double elapsedSeconds, double bpm, double barQuarters);

		// How far a gesture moves this parameter now, a share of its travel; nothing when none does.
		std::optional<float> amount(const juce::String &parameterId) const;
		// Where a gesture stands in its cycle (0 to 1), and what it gives (-1 to 1, its reach included).
		double phase(int module, int slot) const { return phases[at(module, slot)]; }
		double value(int module, int slot) const { return player.given({GesturePlan::indexOf(module, slot), 1.0}).value_or(0.0); }
		LfoParams settings(int module, int slot) const;
		// A module that is off makes no gesture.
		bool isOn(int module) const { return on[static_cast<std::size_t>(module)]; }
		GestureRouting routing() const { return GestureRouting(all()); }

		static double wave(int shape, double phase); // -1 to 1, the shape alone
		static constexpr float SWING = 0.35f; // of a knob's travel at full depth

	private:
		using Value = std::atomic<float> *;
		struct Source
		{
			struct Route
			{
				Value module, target, amount;
			};
			Value wave, rate, depth, sync, division, triplet;
			std::array<Route, gestures::ROUTES> routes;
		};
		static std::size_t at(int module, int slot) { return static_cast<std::size_t>(GesturePlan::indexOf(module, slot)); }
		GestureRouting::Gestures all() const;

		std::array<Source, GesturePlan::GESTURES> sources;
		std::array<Value, NUM_MODULES> powers, bodies;
		std::array<std::array<std::string, LFO_TARGET_COUNT>, NUM_MODULES> ids; // of what a gesture can move
		std::array<bool, NUM_MODULES> on{};
		GesturePlayer player;
		std::array<double, GesturePlan::GESTURES> phases{};
		std::unordered_map<std::string, float> amounts;
		double beats = 0.0, bar = 4.0;
	};
}
