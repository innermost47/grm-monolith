// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "UiContext.h"

// The dialogs of a module: its instrument, its strings, its keys, and what excites it.
class ModuleDialogs
{
public:
	static void showBody(UiContext &ui, int module);
	static void showSource(UiContext &ui, int module);
	static bool hasSource(int exciter); // whether what excites it has a dialog
	static juce::String sourceName(int exciter);
	static void showRoomKeys(UiContext &ui);
};
