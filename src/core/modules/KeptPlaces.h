// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <optional>
#include <juce_audio_processors/juce_audio_processors.h>
#include "core/engine/CoreConstants.hpp"
#include "core/gestures/KnobRests.h"

namespace instrument
{
	// Where the artist has put each module, its gain, its pan and its distance, kept while another preset comes: those that were turned stay as
	// they are, and the others go where that preset wants them. A double click still brings them back to the preset. Message thread only.
	class KeptPlaces
	{
	public:
		using State = juce::AudioProcessorValueTreeState;
		KeptPlaces(State &state, const KnobRests &rests); // before it comes
		void restore() const;							  // after: to the modules that sounded and still do

	private:
		static constexpr int KNOBS = 3;
		static bool sounds(const State &state, int module);
		State &state;
		std::array<std::array<std::optional<float>, KNOBS>, NUM_MODULES> turned{}; // as the host counts them, 0 to 1
	};
}
