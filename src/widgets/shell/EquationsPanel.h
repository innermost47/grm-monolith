// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <memory>
#include "models/window/ui.hpp"

// The left column of every dialog, as in GRM Hand Pan and GRM Guitar: the chain of relations through which a GRM
// network of known physics brought up its equations, and under it the link to grm-core, where that story is told.
class EquationsPanel : public juce::Component
{
public:
	EquationsPanel();

	void paint(juce::Graphics &g) override;
	void resized() override;

	// False when the equations are missing from the binary data.
	bool hasEquations() const { return equations != nullptr; }

private:
	std::unique_ptr<juce::Drawable> equations;
	juce::HyperlinkButton link;
	const ui::Palette &palette = ui::palette();
	ui::Opacity opacity;
	ui::Spacing spacing;
	ui::Typography typography;
	ui::Dimensions dimensions;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EquationsPanel)
};
