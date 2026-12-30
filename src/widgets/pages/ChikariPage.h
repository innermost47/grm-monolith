// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/pages/SettingsPage.h"
#include "widgets/pages/SitarKeyMenu.h"

// The rhythm strings of a sitar or a sarod: open over the main bridge, each with the key that strikes it.
class ChikariPage final : public SettingsPage
{
public:
	ChikariPage(UiContext &context, ModuleControlWatcher &watcher, int module);
	void refresh() override {}

private:
	std::vector<SitarKeyMenu *> menus;
	std::unique_ptr<SitarKeySet> keys;
};
