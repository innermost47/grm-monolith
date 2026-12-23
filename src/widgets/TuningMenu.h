// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <optional>
#include <vector>
#include "../models/TuningProfile.hpp"
#include "LibraryMenu.h"
#include "MenuPill.h"

// The scale of a module by its name: those that come with the plugin and the user's, to take, to save, to give to every module.
class TuningMenu final : public MenuPill, private FrameClock::Listener
{
public:
	TuningMenu(UiContext &context, int module);
	~TuningMenu() override;
	juce::PopupMenu menu(); // each line does what it says

private:
	void frame(double elapsedSeconds) override;
	void readMine();
	const instrument::TuningProfile *known(const instrument::TuningProfile &scale) const;
	bool take(const std::optional<instrument::TuningProfile> &scale);
	void giveToAll();

	UiContext &ui;
	const int module;
	LibraryMenu files;
	std::vector<instrument::TuningProfile> mine;
	std::optional<instrument::TuningProfile> shown;
};
