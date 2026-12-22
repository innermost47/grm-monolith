// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "../DrumKeyboard.h"
#include "SettingsPage.h"

// A drum: the stroke of each key, lit as it is played, and its head.
class DrumPage final : public SettingsPage
{
public:
	DrumPage(UiContext &context, ModuleControlWatcher &watcher, int module);
	void refresh() override;

private:
	DrumKeyboard *keyboard = nullptr;
};
