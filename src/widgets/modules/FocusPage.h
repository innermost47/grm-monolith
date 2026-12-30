// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include "widgets/modules/ModuleTabs.h"

// One module on its own, chosen by its tab. The face is made for the module: an instrument that brings its own (GRM Guitar,
// GRM Hand Pan one day) gives another one here.
class FocusPage final : public juce::Component
{
public:
	explicit FocusPage(UiContext &context);
	void resized() override;

private:
	static std::unique_ptr<juce::Component> makeFace(UiContext &context, int module);
	void show(int module);

	UiContext &ui;
	std::unique_ptr<juce::Component> face;
	ModuleTabs tabs;
};
