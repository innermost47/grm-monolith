// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/knobs/Segments.h"
#include "models/window/ui.hpp"

Segments::Segments(const juce::String &name, const juce::StringArray &labels) : juce::Component(name)
{
	for (int i = 0; i < labels.size(); ++i)
	{
		auto button = std::make_unique<juce::TextButton>(labels[i]);
		button->setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
		button->onClick = [this, i] { choose(i, true); };
		addAndMakeVisible(*button);
		buttons.push_back(std::move(button));
	}
	choose(0, false);
}

void Segments::choose(int index, bool tell)
{
	chosen = index;
	for (std::size_t i = 0; i < buttons.size(); ++i)
		buttons[i]->setToggleState(static_cast<int>(i) == index, juce::dontSendNotification);
	if (tell && onChoose)
		onChoose(index);
}

void Segments::setLit(juce::Colour fill, juce::Colour ink)
{
	for (auto &button : buttons)
	{
		button->setColour(juce::TextButton::buttonOnColourId, fill);
		button->setColour(juce::TextButton::textColourOnId, ink);
	}
}

void Segments::paint(juce::Graphics &g)
{
	const auto area = getLocalBounds().toFloat();
	g.setColour(juce::Colour(ui::palette().obsidian));
	g.fillRoundedRectangle(area, juce::jmin(ui::CONTROL_CORNER + 3.0f, area.getHeight() * 0.5f));
}

void Segments::resized()
{
	constexpr int RIM = 3;
	const auto area = getLocalBounds().reduced(RIM);
	const int count = static_cast<int>(buttons.size());
	for (int i = 0; i < count; ++i)
		buttons[static_cast<std::size_t>(i)]->setBounds(juce::Rectangle<int>::leftTopRightBottom(area.getX() + area.getWidth() * i / count, area.getY(),
			area.getX() + area.getWidth() * (i + 1) / count, area.getBottom()));
}
