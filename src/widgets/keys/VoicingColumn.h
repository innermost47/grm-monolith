// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/knobs/ChoiceColumn.h"
#include "widgets/modules/ModuleControlWatcher.h"

// How many notes a module plays at once: one, one that glides, as many as the keys, or one on each of its strings.
class VoicingColumn final : public ChoiceColumn
{
public:
	VoicingColumn(UiContext &context, ModuleControlWatcher &watcher, int module);
	void refresh();

private:
	int heard(int value) const override;
	ModuleControlWatcher &watcher;
};
