// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/recording/ExportButton.h"
#include "models/window/ui.hpp"

void ExportButton::show(bool busy, double part)
{
	const int now = juce::roundToInt(100.0 * part);
	if (std::exchange(running, busy) == busy && std::exchange(percent, now) == now)
		return;
	percent = now;
	setTitle(busy ? "Stop the export" : "Export");
	setTooltip(busy ? "Stop the export: nothing is left of it" : "Make a file of the take as it is heard");
	repaint();
}

void ExportButton::paintButton(juce::Graphics &g, bool highlighted, bool down)
{
	const auto &p = ui::palette();
	const auto area = getLocalBounds().toFloat().reduced(0.5f);
	const float corner = juce::jmin(10.0f, 0.5f * area.getHeight()), alpha = isEnabled() ? 1.0f : 0.35f;
	const auto gold = juce::Colour(p.gold);
	juce::Path shape;
	shape.addRoundedRectangle(area, corner);
	g.setColour((running ? juce::Colour(p.charcoalDark) : down ? gold.darker(0.15f) : highlighted ? gold.brighter(0.12f) : gold).withMultipliedAlpha(alpha));
	g.fillPath(shape);
	if (running)
	{
		const juce::Graphics::ScopedSaveState kept(g);
		g.reduceClipRegion(shape);
		g.setColour(gold.withAlpha(0.38f));
		g.fillRect(area.withWidth(area.getWidth() * static_cast<float>(percent) / 100.0f));
	}
	if (running || hasKeyboardFocus(true))
	{
		g.setColour(running ? gold.withAlpha(highlighted ? 1.0f : 0.6f) : juce::Colour(p.warmWhite));
		g.strokePath(shape, juce::PathStrokeType(1.0f));
	}
	g.setColour(juce::Colour(running ? p.warmWhite : p.obsidian).withMultipliedAlpha(alpha));
	g.setFont(juce::FontOptions(ui::Typography{}.regular, juce::Font::bold));
	g.drawText(running ? "Stop   " + juce::String(percent) + " %" : juce::String("Export"), getLocalBounds(), juce::Justification::centred);
}
