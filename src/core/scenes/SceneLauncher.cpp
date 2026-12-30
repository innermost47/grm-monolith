// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/scenes/SceneLauncher.h"

namespace instrument
{
	void SceneLauncher::reset()
	{
		heldCount = 0;
		current = -1;
	}

	void SceneLauncher::press(int scene)
	{
		if (scene < 0 || scene >= SEQ_SCENES)
			return;
		forget(scene); // a key pressed again moves to the top
		held[heldCount++] = scene;
		current = scene;
	}

	bool SceneLauncher::release(int scene)
	{
		forget(scene);
		if (scene != current)
			return false;
		current = next();
		return true;
	}

	void SceneLauncher::forget(int scene)
	{
		int kept = 0;
		for (int i = 0; i < heldCount; ++i)
		{
			if (held[i] != scene)
				held[kept++] = held[i];
		}
		heldCount = kept;
	}
}
