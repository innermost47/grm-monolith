// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <optional>
#include <juce_core/juce_core.h>
#include "models/scenes/LiveSoundAccess.hpp"
#include "models/sequencer/PatternInstrument.hpp"
#include "models/scenes/SceneSound.hpp"
#include "models/sequencer/SequencerData.h"

namespace instrument
{
	// Keeps the parameters and the selected scene's sound in sync on the interface's thread, with the instrument of the pattern that
	// each track shows (PatternInstruments). The selected scene's sound is shown in the controls and preset bar even while another
	// scene plays in the DAW. When selection changes, the scene left keeps the live sound and the selected scene's sound is loaded
	// into the parameters (except global session parameters); a scene without a sound keeps the current controls.
	class SceneSoundSync
	{
	public:
		using Live = LiveSoundAccess;

		SceneSoundSync(SequencerData &data, Live live);

		// The restored parameters already contain the latest edits, even if the last timer tick missed them.
		void restoreSession(const std::optional<juce::String> &preset, bool dirty);

		// Called often (a timer of the interface's thread) with the selected scene (-1: none).
		void update(int selectedScene);
		void recall(int selectedScene); // what was kept for it comes back, over the knobs
		bool followsSelection() const { return selected == data.editedScene.load() && displayed == patternsOf(selected); }
		int selectedScene() const { return selected; }
		SceneSound liveSound() const; // what the knobs hold, and the other instruments of the scene

		void hold(const SceneSound &sound);		 // the knobs have it already: a sound that was chosen, for this scene alone
		void align(SceneSound &sound) const;	 // of its instruments, those of the patterns in sight are shown
		void loaded();							 // a whole sound came into the knobs: it is for every pattern of the scene
		// The instrument of a pattern: to take it along, to paste it, to give it to every pattern of its track.
		std::optional<PatternInstrument> instrumentOf(PatternId id) const;
		void bring(PatternId id, const PatternInstrument &instrument);
		void spread(PatternId id);
		// One bit a pattern: those of a track where something is written.
		static unsigned written(const SequencerData &data, int scene, int track);

	private:
		void keepLiveSound();
		void lend(int scene);
		bool isKept(int scene) const { return data.isEdited(scene) || data.sounds.has(scene); }
		SequencerData::ScenePatterns patternsOf(int scene) const; // those that are shown
		std::optional<SceneSound> soundOf(int scene) const;
		void change(int scene, const SceneSound &sound); // its instruments, or their patterns

		SequencerData &data;
		Live live;
		int selected = -1;
		Lineup played;		// by the knobs
		int lastHeard = -1; // SequencerData::soundScene last seen
		SequencerData::ScenePatterns seen{}, displayed{};
	};
}
