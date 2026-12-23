// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <optional>
#include <juce_core/juce_core.h>
#include "models/LiveSoundAccess.hpp"
#include "models/SceneSound.hpp"
#include "models/SequencerData.h"

namespace instrument
{
	// Keeps the parameters and the selected scene's sound in sync on the interface's thread. The selected
	// scene's sound is shown in the controls and preset bar even while another scene plays in the DAW. When
	// selection changes, the scene left keeps the live sound and the selected scene's sound is loaded into the
	// parameters (the session's excepted); a scene without a sound keeps the current controls.
	class SceneSoundSync
	{
	public:
		using Live = LiveSoundAccess;

		SceneSoundSync(SequencerData &data, Live live);

		// The restored parameters already contain the latest edits, even if the last timer tick missed them.
		void restoreSession(const std::optional<juce::String> &preset, bool dirty);

		// Called often (a timer of the interface's thread) with the selected scene (-1: none).
		void update(int selectedScene);
		int selectedScene() const { return selected; }
		SceneSound liveSound() const;

	private:
		void keepLiveSound();

		SequencerData &data;
		Live live;
		int selected = -1;
		int lastHeard = -1; // SequencerData::soundScene last seen
	};
}
