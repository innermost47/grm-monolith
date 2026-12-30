// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include "models/scenes/SceneSnapshot.hpp"
#include "models/sequencer/SequencerData.h"

namespace instrument
{
	// The scenes as the interface handles them: where each lies (bank, slot, name), and copying one onto another
	// (its patterns and its sound).
	class SceneBank
	{
	public:
		static int bankOf(int scene) { return scene / SEQ_SCENES_PER_BANK; }
		static int slotOf(int scene) { return scene % SEQ_SCENES_PER_BANK; }
		static int index(int bank, int slot) { return bank * SEQ_SCENES_PER_BANK + slot; }
		// "A1" to "D16".
		static std::string name(int scene);

		static SceneSnapshot copy(const SequencerData &data, int scene);
		static void paste(SequencerData &data, int scene, const SceneSnapshot &snapshot);
		// Only the patterns that differ from `now`, and each is the one its track plays.
		static void pasteMusic(SequencerData &data, int scene, const SceneSnapshot &snapshot, const SceneSnapshot &now);
		// The first untouched scene after `scene` in its bank (going round to the bank's start); -1 when every
		// other scene of the bank is in use.
		static int cloneTarget(const SequencerData &data, int scene);
		// Copies a scene into its cloneTarget and returns it (-1: the bank is full, nothing is written).
		static int clone(SequencerData &data, int scene);
	};
}
