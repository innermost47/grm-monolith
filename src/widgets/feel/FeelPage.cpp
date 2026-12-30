// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/feel/FeelPage.h"

FeelPage::FeelPage(UiContext &context) : board(context), mandala(context)
{
	setName("Feel");
	window.setName("Feel settings");
	window.setViewedComponent(&board, false);
	window.setScrollBarsShown(true, false);
	window.setScrollOnDragMode(juce::Viewport::ScrollOnDragMode::never); // a knob is dragged there
	addAndMakeVisible(window);
	addAndMakeVisible(mandala);
}

void FeelPage::resized()
{
	if (getLocalBounds().isEmpty())
		return;
	const FeelPlan plan(getWidth(), getHeight());
	window.setBounds(plan.window);
	board.lay(plan);
	mandala.setBounds(plan.flower);
}
