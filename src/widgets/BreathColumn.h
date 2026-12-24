// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "ChoiceColumn.h"
#include "ModuleControlWatcher.h"

// What the player of a module does when the air runs out. Nothing where nobody blows.
class BreathColumn final : public ChoiceColumn
{
public:
	BreathColumn(UiContext &context, ModuleControlWatcher &watcher, int module);
	void refresh();

private:
	ModuleControlWatcher &watcher;
};
