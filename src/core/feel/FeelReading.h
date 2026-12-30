// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <optional>
#include <juce_audio_processors/juce_audio_processors.h>
#include "core/feel/FeelHistory.h"
#include "models/feel/FeelRange.hpp"
#include "models/sequencer/SequencerData.h"

namespace instrument
{
	// Where Feel takes a module now, for the threads that do not make sound: its three knobs, and the energy they shape.
	class FeelReading
	{
	public:
		FeelReading(const juce::AudioProcessorValueTreeState &itsState, const SequencerData &sequencer) : state(itsState), data(sequencer) {}

		bool follows(int module) const { return place::isModule(module) && data.feel.hears(module); }
		std::optional<FeelHistory::Moment> latest() const; // of the ensemble, while something plays
		FeelRange range(int module) const;
		// What becomes of a stroke written halfway, 0 to 1. None when the module follows nobody, or nothing plays.
		std::optional<double> effort(int module) const;
		std::optional<double> stored(int module) const; // what will hold it once nobody plays, 0 to 1
		// The same as effort() from the energy as FeelHistory keeps it.
		static double effortOf(float energy, const FeelRange &range) { return FeelRange::effort(range.at(oddsOf(energy))); }
		static double oddsOf(float share) { return (2.0 * share - 1.0) * feel::LIFT; }

	private:
		std::optional<FeelHistory::Moment> latestOf(int module) const { return follows(module) ? latest() : std::nullopt; }
		const juce::AudioProcessorValueTreeState &state;
		const SequencerData &data;
	};
}
