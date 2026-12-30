// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/pages/SettingsPage.h"
#include "widgets/pages/StringCourseMenu.h"

// The strings of a module: which one plays, what they rest on, and the lid of a piano.
class StringsPage final : public SettingsPage
{
public:
	StringsPage(UiContext &context, ModuleControlWatcher &watcher, int module);
	void refresh() override;

private:
	StringCourseMenu *course = nullptr;
	ParamSwitch *drone = nullptr;
	ParamMenu *top = nullptr, *thread = nullptr, *tool = nullptr;
	std::vector<ParamSwitch *> table; // of a piano
	int strings = -1;
};
