// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <optional>
#include <unordered_map>
#include <juce_audio_processors/juce_audio_processors.h>
#include "models/SequencerData.h"
#include "models/StepTouch.hpp"

namespace instrument
{
	// Where the curves of the sequencer hold the knobs while it plays, for the eye: those of a phrase, at the place the audio
	// has reached in it, and those of the steps. Message thread only.
	class SequencePreview
	{
	public:
		SequencePreview(juce::AudioProcessorValueTreeState &parameters, const SequencerData &sequencer) : state(parameters), data(sequencer) {}

		void advance();
		// Where a curve holds this parameter now, a share of its travel; nothing when none does.
		std::optional<float> position(const juce::String &parameterId) const;

	private:
		void readPhrase(int track);
		void readSteps(int track);

		juce::AudioProcessorValueTreeState &state;
		const SequencerData &data;
		std::array<StepTouch, SEQ_TRACKS> touches; // of the last step played by each track
		std::unordered_map<std::string, float> positions;
	};
}
