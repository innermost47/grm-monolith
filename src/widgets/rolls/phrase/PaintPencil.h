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
		auto name = box.withHeight(height * 0.60f);
		if (getWidth() >= 54)
		{
			auto icon = name.removeFromLeft(16.0f).reduced(2.0f);
			g.strokePath(glyph, juce::PathStrokeType(1.45f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded),
				glyph.getTransformToScaleToFit(icon, true));
		}
		g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
		g.drawFittedText(getButtonText(), name.toNearestInt(), juce::Justification::centred, 1, 0.65f);
		g.setColour((on ? ink : gold).withMultipliedAlpha(opacity));
		g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
		const auto label = code == 'c' ? juce::String("Shift C") : juce::String::charToString(static_cast<juce::juce_wchar>(code));
		g.drawText(label, box.withTrimmedTop(height * 0.52f), juce::Justification::centred);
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
	juce::Path glyph;
	bool borrowed = false;
};
