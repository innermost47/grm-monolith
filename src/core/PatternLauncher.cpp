// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/PatternLauncher.h"

namespace instrument
{
	void PatternLauncher::reset()
	{
		heldCount = 0;
		current = -1;
	}

	void PatternLauncher::press(int pattern)
	{
		if (pattern < 0 || pattern >= SEQ_PATTERNS)
			return;
		forget(pattern); // a key pressed again moves to the top
		held[heldCount++] = pattern;
	}

	bool PatternLauncher::release(int pattern)
	{
		forget(pattern);
		if (pattern != current)
			return false;
		current = -1;
		return true;
	}

	int PatternLauncher::atBarLine()
	{
		current = heldCount > 0 ? held[heldCount - 1] : -1;
		return current;
	}

	void PatternLauncher::forget(int pattern)
	{
		int kept = 0;
		for (int i = 0; i < heldCount; ++i)
		{
			if (held[i] != pattern)
				held[kept++] = held[i];
		}
		heldCount = kept;
	}
}
