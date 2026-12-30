// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	// The scenes' MIDI mode: a pressed key launches its scene immediately, the last one pressed first; let go,
	// the next held scene takes over. Audio thread only, never allocates.
	class SceneLauncher
	{
	public:
		void reset();
		void press(int scene);
		// Returns true when the key let go was the playing scene's: its notes must stop now.
		bool release(int scene);
		int playing() const { return current; }
		// The last pressed scene whose key is still held (-1: none).
		int next() const { return heldCount > 0 ? held[heldCount - 1] : -1; }

	private:
		int held[SEQ_SCENES] = {}; // the held keys' scenes, in the order they were pressed
		int heldCount = 0;
		int current = -1;

		void forget(int scene);
	};
}
