// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <vector>
#include <juce_audio_processors/juce_audio_processors.h>
#include "core/modules/PlayerPairs.h"

namespace instrument
{
	// Who plays what, as the modules say it, and those that find each other (PlayerPairs). Message thread only.
	class PlayerLinks
	{
	public:
		using State = juce::AudioProcessorValueTreeState;

		explicit PlayerLinks(State &itsState) : state(itsState) {}
		Players read() const; // the ties that hold
		void write(const Players &players) const;
		PlayerPairs::Parts parts() const;

		// After instruments changed: `before`, the sound as it was, in the order of the parameters.
		void settle(const std::vector<float> &before) const;
		void settleAnew() const; // all of them at once: nothing of what was tied is meant for them

	private:
		Players asked() const; // as the knobs say it
		static std::array<float, NUM_MODULES> eachIn(const std::vector<float> &values, const char *suffix);
		State &state;
	};
}
