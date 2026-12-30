// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/shell/EquationsPanel.h"
#include "services/ServiceConstants.hpp"
#include "style/Assets.h"

EquationsPanel::EquationsPanel() : link("grm-core", juce::URL(instrument::GRM_CORE_PAGE))
{
	if (const auto svg = Assets::svg("grm-equations.svg"))
		equations = juce::Drawable::createFromSVG(*svg);
	if (equations != nullptr)
		equations->replaceColour(juce::Colours::black, juce::Colour(palette.warmWhite));

	link.setFont(juce::FontOptions(typography.small), false, juce::Justification::centred);
	link.setColour(juce::HyperlinkButton::textColourId, juce::Colour(palette.mediumGrey));
	link.setTooltip("The GRM engine that brought these equations up from a network of known physics");
	addAndMakeVisible(link);
}

void EquationsPanel::paint(juce::Graphics &g)
{
	if (equations == nullptr)
		return;
	const auto area = getLocalBounds().withTrimmedBottom(dimensions.modalRow).reduced(spacing.xl).toFloat();
	equations->drawWithin(g, area, juce::RectanglePlacement::centred, opacity.alpha06);
}

void EquationsPanel::resized()
{
	link.setBounds(getLocalBounds().removeFromBottom(dimensions.modalRow));
}
