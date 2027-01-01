// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/tuning/TuningProfile.hpp"
#include "widgets/projects/LibraryPill.h"

// The scale of a module by its name: those that come with the plugin and the user's, to take, to save, to give to every module.
class TuningMenu final : public LibraryPill<instrument::TuningProfile>
{
public:
	static constexpr int EVERY = -1;
	TuningMenu(UiContext &context, int module); // or EVERY: what is taken goes to the four of them

private:
	const instrument::TuningProfile *known() const override;
	juce::String unnamed() const override;
	void addMore(juce::PopupMenu &menu) override;
	void giveToAll();

	UiContext &ui;
	const int module;
};
