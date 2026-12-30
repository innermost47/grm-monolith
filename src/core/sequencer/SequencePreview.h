// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <optional>
#include <unordered_map>
#include <unordered_set>
#include <juce_audio_processors/juce_audio_processors.h>
#include "models/sequencer/SequencerData.h"
#include "models/sequencer/StepTouch.hpp"

namespace instrument
{
	// Where the curves of the sequencer hold the knobs while it plays, for the eye: those of a phrase, at the place the audio
	// has reached in it, and those of the steps. Message thread only.
	class SequencePreview
	{
	public:
		SequencePreview(juce::AudioProcessorValueTreeState &parameters, const SequencerData &sequencer) : state(parameters), data(sequencer) {}

		void advance();
		// Whether a curve of the edited scene holds this parameter when it plays.
		bool isCurved(const juce::String &parameterId) const { return curved.count(parameterId.toStdString()) > 0; }
		// Where a curve holds this parameter now, a share of its travel; nothing when none does.
		std::optional<float> position(const juce::String &parameterId) const;

	private:
		void listCurves();
		void readPhrase(int track);
		void readSteps(int track);

		juce::AudioProcessorValueTreeState &state;
		const SequencerData &data;
		std::array<StepTouch, SEQ_TRACKS> touches; // of the last step played by each track
		std::unordered_map<std::string, float> positions;
		std::array<PhraseBank::Shared, SEQ_TRACKS> listed; // the phrases `curved` was made from
		std::unordered_set<std::string> curved;
	};
}
