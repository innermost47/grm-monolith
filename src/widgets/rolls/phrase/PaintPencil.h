// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/window/ui.hpp"

// One original SVG path per tool. The key stays visible even when the pointer leaves.
class PaintPencil final : public juce::TextButton
{
public:
	PaintPencil(const char *label, int shortcut, const char *path)
		: juce::TextButton(label), code(shortcut), glyph(juce::Drawable::parseSVGPath(path))
	{
		setName(label);
		setMouseClickGrabsKeyboardFocus(false);
	}

	void paintButton(juce::Graphics &g, bool over, bool down) override
	{
		const auto &p = ui::palette();
		const bool on = getToggleState() || down || borrowed;
		const auto gold = juce::Colour(p.goldLight);
		const auto ink = juce::Colour(on ? p.obsidian : p.warmWhite);
		const auto box = getLocalBounds().toFloat();
		const auto height = box.getHeight();
		const float opacity = isEnabled() ? 1.0f : 0.4f;
		g.setColour(on ? gold : gold.withAlpha(over ? 0.20f : 0.065f));
		g.fillRoundedRectangle(box, 5.0f);
		g.setColour(ink.withMultipliedAlpha(opacity));
		// Its name, then its drawing beside its key: one column in the middle, the same on every button.
		g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
		g.drawFittedText(getButtonText(), box.withHeight(height * 0.54f).toNearestInt(), juce::Justification::centred, 1, 0.65f);
		const juce::Font font(juce::FontOptions(10.0f, juce::Font::bold));
		const auto label = code == 'c' ? juce::String("Shift C") : juce::String::charToString(static_cast<juce::juce_wchar>(code));
		auto key = box.withTrimmedTop(height * 0.5f).withTrimmedBottom(height * 0.06f);
		if (box.getWidth() >= ROOM)
		{
			key = key.withSizeKeepingCentre(ICON + GAP + juce::GlyphArrangement::getStringWidth(font, label) + 1.0f, key.getHeight());
			g.strokePath(glyph, juce::PathStrokeType(1.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded),
				glyph.getTransformToScaleToFit(key.removeFromLeft(ICON).withSizeKeepingCentre(ICON, ICON), true));
			key.removeFromLeft(GAP);
		}
		g.setColour((on ? ink : gold).withMultipliedAlpha(opacity));
		g.setFont(font);
		g.drawText(label, key, juce::Justification::centred, false);
	}

	void lend(bool yes)
	{
		if (borrowed != yes)
		{
			borrowed = yes;
			repaint();
		}
	}

	const int code;
private:
	static constexpr float ICON = 12.0f, GAP = 5.0f, ROOM = 54.0f; // px; the width that shows every drawing, that of Shift C included
	juce::Path glyph;
	bool borrowed = false;
};
