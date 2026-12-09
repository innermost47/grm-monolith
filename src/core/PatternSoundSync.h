// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <vector>
#include <juce_core/juce_core.h>
#include "core/ParameterSource.h"
#include "models/PatternSound.hpp"
#include "models/SequencerData.h"

namespace instrument
{
	// Keeps the parameters and the active pattern's sound one and the same (interface's thread). The active
	// pattern is the edited one in the notes' MIDI mode, the playing one in the patterns' mode. While a pattern is
	// active and in use (steps or a sound), the live sound is its sound: knobs and presets included. When another
	// becomes active, the one left keeps the live sound, then the new one's sound is written into the parameters
	// (the session's excepted) with its preset's name; a pattern without a sound keeps the sound playing.
	class PatternSoundSync
	{
	public:
		struct Live
		{
			const ParameterSource *parameters = nullptr;
			// Writes a sound's values into the parameters, the session's excepted.
			std::function<void(const std::vector<float> &)> write;
			std::function<juce::String()> presetName;
			std::function<void(const juce::String &)> showPreset;
		};

		PatternSoundSync(SequencerData &data, Live live);

		// Called often (a timer of the interface's thread) with the active pattern (-1: none).
		void update(int activePattern);
		int activePattern() const { return active; }

	private:
		PatternSound liveSound() const;
		void keepLiveSound();

		SequencerData &data;
		Live live;
		int active = -1;
		int lastHeard = -1; // SequencerData::soundPattern last seen
	};
}
