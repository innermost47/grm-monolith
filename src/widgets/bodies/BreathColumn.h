// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/knobs/ChoiceColumn.h"
#include "widgets/modules/ModuleControlWatcher.h"

// What the player of a module does when the air runs out. Nothing where nobody blows.
class BreathColumn final : public ChoiceColumn
{
public:
	BreathColumn(UiContext &context, const ModuleControlWatcher &watcher, int module);
	void refresh();

private:
	const ModuleControlWatcher &watcher;
};
