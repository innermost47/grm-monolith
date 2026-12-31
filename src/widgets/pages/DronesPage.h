// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "models/drones/DronePlay.hpp"
#include "widgets/pages/SettingsPage.h"

// The notes a module holds under the melody of the others: the key that starts each one, what it sounds, and when they enter.
class DronesPage final : public SettingsPage
{
public:
	DronesPage(UiContext &context, ModuleControlWatcher &watcher, int module);
	void refresh() override;

private:
	ParamMenu *start = nullptr;
	ParamKnob *after = nullptr, *strength = nullptr;
	std::array<ParamMenu *, instrument::DronePlay::MOST> keys{}, notes{};
};
