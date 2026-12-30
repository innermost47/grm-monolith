// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "models/window/ViewState.hpp"
#include "widgets/modules/ModuleControlWatcher.h"
#include "widgets/shell/UiContext.h"
#include "widgets/pages/ModulePage.h"

// The pages a module has in Focus: they follow its body and what excites it.
class ModulePages
{
public:
	static std::vector<instrument::FocusTopic> of(const ModuleControlWatcher &watcher);
	static juce::String nameOf(instrument::FocusTopic topic, const ModuleControlWatcher &watcher);
	static std::unique_ptr<ModulePage> make(instrument::FocusTopic topic, UiContext &context, ModuleControlWatcher &watcher, int module);
	// The page of the instrument itself: its strings, its drum, or its keys.
	static instrument::FocusTopic instrumentOf(const ModuleControlWatcher &watcher);
	// Shows the module in Focus, at that page.
	static void open(UiContext &context, int module, instrument::FocusTopic topic);
};
