// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include "models/window/MenuExtra.hpp"
#include "models/window/SlotOffer.hpp"
#include "widgets/sequencer/SlotRow.h"

// The menu of a key, the same for a scene and for a pattern: copy, paste, clone to the next free one, clear. A pattern may give
// its instrument to the others.
class SlotMenu
{
public:
	enum class Act { Copy = 1, Paste, Clone, Clear, Spread };
	static void show(SlotRow &row, int slot, const SlotOffer &offer, std::function<void(Act)> then, MenuExtra extra = {}); // not called once the row is gone
};
