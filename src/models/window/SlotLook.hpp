// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

// How one key of a row looks (SlotRow): the one that is shown, the one that is heard, the one that waits for its bar, those that hold something.
struct SlotLook
{
	bool shown = false, heard = false, waiting = false, used = false;

	bool operator==(const SlotLook &other) const { return shown == other.shown && heard == other.heard && waiting == other.waiting && used == other.used; }
	bool operator!=(const SlotLook &other) const { return !(*this == other); }
};
