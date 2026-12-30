// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/modules/InstrumentMenu.h"
#include "widgets/pages/SettingsPage.h"

// What the bridge of a string stands on: the table, the bowl, the bridge itself, and how much of them is heard.
class BodyPage final : public SettingsPage
{
public:
	BodyPage(UiContext &context, ModuleControlWatcher &watcher, int module);
	void refresh() override;

private:
	ParamMenu *kind = nullptr, *wood = nullptr, *carrier = nullptr;
	juce::Component *response = nullptr;
};
