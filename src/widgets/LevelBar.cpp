// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "LevelBar.h"

namespace
{
	constexpr float RELEASES = 6.0f; // 1/s
	constexpr float GAP = 3.0f, MARK = 3.0f;
}

LevelBar::LevelBar(UiContext &context, const juce::String &parameterId, juce::Colour colour, Peaks peaks)
	: ParamControl(context, parameterId, colour), read(std::move(peaks)), link(context.state, parameterId, slider)
{
	slider.setName(parameterId);
	slider.setSliderStyle(juce::Slider::LinearHorizontal);
	slider.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
	slider.setAlpha(0.0f);
	slider.setPopupDisplayEnabled(true, false, nullptr);
	slider.setDoubleClickReturnValue(true, parameter.convertFrom0to1(parameter.getDefaultValue()));
	slider.onValueChange = [this] { repaint(); };
	addAndMakeVisible(slider);
	adopt(slider);
}

void LevelBar::frame(double elapsed)
{
	ParamControl::frame(elapsed);
	if (!isShowing())
		return;
	const auto peaks = read();
	bool changed = false;
	const float fall = std::exp(-RELEASES * static_cast<float>(elapsed));
	for (std::size_t side = 0; side < levels.size(); ++side)
	{
		const float now = juce::jlimit(0.0f, 1.0f, 1.0f - juce::Decibels::gainToDecibels(peaks[side], ui::FLOOR_DB) / ui::FLOOR_DB);
		const float shown = juce::jmax(now, levels[side] * fall);
		changed |= std::abs(shown - levels[side]) * static_cast<float>(getWidth()) > 0.4f;
		if (std::abs(shown - levels[side]) * static_cast<float>(getWidth()) > 0.4f)
			levels[side] = shown;
	}
	const bool hot = juce::jmax(levels[0], levels[1]) >= ui::CLIP_FROM;
	if (changed || std::exchange(clips, hot) != hot)
		repaint();
}

void LevelBar::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	auto area = getLocalBounds().toFloat();
	const float height = (area.getHeight() - GAP) / 2.0f;
	for (std::size_t side = 0; side < levels.size(); ++side)
	{
		const auto bar = juce::Rectangle<float>(area.getX(), area.getY() + static_cast<float>(side) * (height + GAP), area.getWidth(), height);
		g.setColour(juce::Colour(p.obsidian));
		g.fillRoundedRectangle(bar, 3.0f);
		if (levels[side] > 0.01f)
		{
			g.setColour(clips ? juce::Colour(p.terracottaLight) : accent);
			g.fillRoundedRectangle(bar.withWidth(bar.getWidth() * levels[side]), 3.0f);
		}
	}
	const float x = area.getX() + (area.getWidth() - MARK) * parameter.getValue();
	g.setColour(isBeingLearned() ? juce::Colour(p.amber) : juce::Colour(p.warmWhite));
	g.fillRoundedRectangle(x, area.getY() - 1.0f, MARK, area.getHeight() + 2.0f, 1.5f);
}
