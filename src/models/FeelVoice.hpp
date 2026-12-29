// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// The last keys an interpreter chose, so that the others leave them room.
	struct FeelVoice
	{
		int pitch = -1, previous = -1;
		double onset = -1.0, prior = -1.0;
	};
}
