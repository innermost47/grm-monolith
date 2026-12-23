// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "../core/ParameterRegistry.h"
#include "ModuleControlWatcher.h"

// What the knobs of every module mean now, for the parts of the window that name them from outside the module.
class ModuleViews
{
public:
	explicit ModuleViews(juce::AudioProcessorValueTreeState &state)
	{
		for (int m = 0; m < instrument::NUM_MODULES; ++m)
			watchers.push_back(std::make_unique<ModuleControlWatcher>(state, juce::String(instrument::ParameterRegistry::modulePrefix(m)), [this] { ++changes; }));
	}
	const ModuleControlWatcher &of(int module) const { return *watchers[static_cast<std::size_t>(module)]; }
	int version() const { return changes; } // grows with each change

private:
	std::vector<std::unique_ptr<ModuleControlWatcher>> watchers;
	int changes = 0;
};
