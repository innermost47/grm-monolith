// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/shell/SideTip.h"
#include "models/window/ui.hpp"
#include "style/Theme.hpp"

namespace
{
	constexpr int GAP = 9; // px, from what it names
}

SideTip::SideTip()
{
	setName("Side tip");
	setInterceptsMouseClicks(false, false);
	setAlwaysOnTop(true);
	setVisible(false);
}

void SideTip::showBeside(const juce::Component &target, const juce::String &text)
{
	auto *parent = getParentComponent();
	if (parent == nullptr)
		return;
	shown = text;
	const auto size = grm::CustomLookAndFeel::getInstance().getTooltipBounds(text, {}, parent->getLocalBounds());
	const auto beside = parent->getLocalArea(&target, target.getLocalBounds());
	setBounds(juce::Rectangle<int>(beside.getRight() + GAP, beside.getCentreY() - size.getHeight() / 2, size.getWidth(), size.getHeight()).constrainedWithin(parent->getLocalBounds()));
	setVisible(true);
	repaint();
}

void SideTip::paint(juce::Graphics &g) { grm::CustomLookAndFeel::getInstance().drawTooltip(g, shown, getWidth(), getHeight()); }
