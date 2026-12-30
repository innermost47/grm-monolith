// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/modules/InstrumentMenu.h"
#include "widgets/modules/ModuleControlWatcher.h"

// What a module is made of: its body, or every string of the instrument it was given.
class MaterialMenu final : public juce::Component
{
public:
	MaterialMenu(UiContext &context, int module);
	void refresh(const ModuleControlWatcher &watcher);
	void resized() override;

private:
	UiContext &ui;
	const juce::String prefix;
	ParamMenu body;
	InstrumentMenu strings;
};
