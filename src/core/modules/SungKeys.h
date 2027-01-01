// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "core/gestures/KnobRests.h"
#include "models/window/ViewState.hpp"

namespace instrument
{
	// What the artist made of the keys of a voice, notes, a mouth or the words of the song: a voice from the factory that leaves the question
	// open, chosen after others, takes it up again. Made before another sound comes, settled after. Message thread only.
	class SungKeys
	{
	public:
		using State = juce::AudioProcessorValueTreeState;
		SungKeys(State &state, KnobRests &rests, ViewState &view);
		void settle(bool restores, unsigned modules = ~0u) const; // not over a sound of the user, which is as it was saved

	private:
		State &state;
		KnobRests &rests;
		ViewState &view;
	};
}
