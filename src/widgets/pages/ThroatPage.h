// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/pages/SettingsPage.h"

// What the voice that sings words is made of: its throat, its chest and its folds (VoiceFlesh).
class ThroatPage final : public SettingsPage
{
public:
	ThroatPage(UiContext &context, ModuleControlWatcher &watcher, int module);
	void refresh() override { refreshKnobs(); }
};
