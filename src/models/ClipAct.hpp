// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// What is done to a selection, whether steps, notes or a curve hold it.
	enum class ClipAct { SelectAll, Cut, Copy, Paste, Duplicate, Delete };
}
