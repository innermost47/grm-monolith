// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/dice/AssemblyDraw.h"
#include "widgets/shell/IconButton.h"
#include "widgets/shell/UiContext.h"

// Assembles a string instrument at random in a module, as one change to undo.
class AssemblyDice final : public IconButton
{
public:
	AssemblyDice(UiContext &context, int module);

private:
	instrument::AssemblyDraw::Dice dice;
	instrument::Assembly last;
};
