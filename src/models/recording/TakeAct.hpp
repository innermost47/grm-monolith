// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// What a button or a key asks of the take that is open.
	enum class TakeAct { Play, Loop, Original, Alone, Undo, Redo, CutOut, KeepOnly, Silence, Cut, Copy, Paste, All, None, StartOver, Bars, Closer, Farther, Fit, Start, End, Follow };
}
