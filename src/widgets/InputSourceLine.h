// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "../models/FaderScale.hpp"
#include "../models/InputLevels.hpp"
#include "../models/ui.hpp"
#include "../style/MenuPlace.h"
#include "../style/TextWidth.h"

// A raw input can be metered before it is selected, even with monitoring off.
class InputSourceLine final : public juce::PopupMenu::CustomComponent
{
public:
	InputSourceLine(std::shared_ptr<instrument::InputLevels> levels, int code, const juce::String &label, bool selected, juce::Colour ink)
		: source(std::move(levels)), first(instrument::input::channel(code)), count(instrument::input::stereo(code) ? 2 : 1),
		  text(label), ticked(selected), colour(ink), refresh(this, [this] { update(); })
	{
		if (source->readers.fetch_add(1) == 0)
			source->clear();
		setName(label);
	}

	~InputSourceLine() override { --source->readers; }

	void getIdealSize(int &width, int &height) override
	{
		width = ui::textWidth(juce::Font(juce::FontOptions(ui::Typography{}.regular)), text) + METER + 64;
		height = ui::MENU_ROW;
	}

	void paint(juce::Graphics &g) override
	{
		auto row = getLocalBounds();
		auto well = row.removeFromRight(METER).reduced(6, 8).toFloat();
		getLookAndFeel().drawPopupMenuItem(g, row, false, true, isItemHighlighted(), ticked, false, text, {}, nullptr, nullptr);
		const float height = well.getHeight() / count;
		for (int i = 0; i < count; ++i)
		{
			const auto bar = well.removeFromTop(height).reduced(0.0f, 1.0f);
			g.setColour(juce::Colour(ui::palette().obsidian));
			g.fillRoundedRectangle(bar, 2.0f);
			g.setColour(shares[i] >= 1.0f ? juce::Colour(ui::palette().terracotta) : colour);
			g.fillRoundedRectangle(bar.withWidth(bar.getWidth() * shares[i]), 2.0f);
		}
	}

private:
	void update()
	{
		bool changed = false;
		for (int i = 0; i < count; ++i)
		{
			const float peak = source->peaks[first + i].load(std::memory_order_relaxed);
			const auto value = static_cast<float>(instrument::FaderScale{}.shareOfGain(peak));
			if (std::abs(value - shares[i]) * METER >= 0.5f || (value == 0.0f && shares[i] != 0.0f))
			{
				shares[i] = value;
				changed = true;
			}
		}
		if (changed)
			repaint();
	}

	static constexpr int METER = 92;
	std::shared_ptr<instrument::InputLevels> source;
	const int first, count;
	const juce::String text;
	const bool ticked;
	const juce::Colour colour;
	float shares[2]{};
	juce::VBlankAttachment refresh;
};
