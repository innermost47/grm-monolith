// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <optional>
#include <juce_core/juce_core.h>
#include "models/LiveSoundAccess.hpp"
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
		using Live = LiveSoundAccess;

		PatternSoundSync(SequencerData &data, Live live);

		// The restored parameters already contain the latest edits, even if the last timer tick missed them.
		void restoreSession(const std::optional<juce::String> &preset, bool dirty);

		// Called often (a timer of the interface's thread) with the selected pattern (-1: none).
		void update(int selectedPattern);
		int selectedPattern() const { return selected; }
		PatternSound liveSound() const;

	private:
		void keepLiveSound();

		SequencerData &data;
		Live live;
		int selected = -1;
		int lastHeard = -1; // SequencerData::soundPattern last seen
	};
}
