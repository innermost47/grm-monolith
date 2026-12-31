// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/pages/SettingsPage.h"

// How a module answers its keys: what plays it, which keys, how many notes at once, and when.
class KeysPage final : public SettingsPage
{
public:
	KeysPage(UiContext &context, ModuleControlWatcher &watcher, int module);
	void refresh() override;

private:
	void refreshMeend();
	ParamMenu *voicing = nullptr;
	ParamSwitch *automatic = nullptr, *blank = nullptr, *following = nullptr, *mouth = nullptr, *words = nullptr, *ties = nullptr, *rests = nullptr;
	ParamKnob *travel = nullptr;
};
