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
	// Keeps the parameters and the selected pattern's sound in sync on the interface's thread. The selected
	// pattern's sound is shown in the controls and preset bar even while another pattern plays in the DAW. When
	// selection changes, the pattern left keeps the live sound and the selected pattern's sound is loaded into the
	// parameters (the session's excepted); a pattern without a sound keeps the current controls.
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

		// Called often (a timer of the interface's thread) with the selected pattern (-1: none).
		void update(int selectedPattern);
		int selectedPattern() const { return selected; }

	private:
		PatternSound liveSound() const;
		void keepLiveSound();

		SequencerData &data;
		Live live;
		int selected = -1;
		int lastHeard = -1; // SequencerData::soundPattern last seen
	};
}
