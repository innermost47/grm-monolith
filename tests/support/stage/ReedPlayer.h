// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "support/stage/HeldNote.h"

namespace grmtest
{
	// One reed instrument of the list, made of its knobs.
	class ReedPlayer : public HeldNote
	{
	public:
		explicit ReedPlayer(int made);
	};
}
