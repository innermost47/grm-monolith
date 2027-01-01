// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <optional>
#include <vector>
#include <juce_audio_processors/juce_audio_processors.h>

namespace instrument
{
	// The scales of every module as one: what they agree on, and what is given to all of them. A note keeps its place on the keys, whatever
	// the tonic each module counts it from. Message thread only.
	class SharedTuning
	{
	public:
		using State = juce::AudioProcessorValueTreeState;
		explicit SharedTuning(State &watched) : state(watched) {}

		std::optional<double> commas(int note) const; // away from equal temperament, 0 for C; none when they differ
		std::optional<int> tonic() const;
		bool sameScale() const; // degree by degree, each from its own tonic

		double commasOf(int module, int note) const;
		std::vector<juce::RangedAudioParameter *> knobsOf(int note) const; // one a module
		void setNote(int note, double commas) const;
		void setTonic(int tonic) const; // each scale goes along with it

	private:
		int tonicOf(int module) const;
		State &state;
	};
}
