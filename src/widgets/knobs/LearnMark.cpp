// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/knobs/LearnMark.h"
#include "models/window/ui.hpp"

namespace
{
	constexpr int WORDS_WIDTH = 92, WORDS_HEIGHT = 22, AROUND = 4; // px
	constexpr float LINE = 2.5f, CORNER = 9.0f;
}

LearnMark::LearnMark()
{
	setName("Learn mark");
	setInterceptsMouseClicks(false, false);
	setAlwaysOnTop(true);
	setVisible(false);
}

void LearnMark::put(juce::Component &target, juce::Rectangle<int> area)
{
	marked = &target;
	place = area;
}

void LearnMark::follow(bool waiting, bool lit)
{
	auto *over = getParentComponent();
	const bool shown = waiting && over != nullptr && marked != nullptr && marked->isShowing();
	if (shown)
	{
		const auto button = over->getLocalArea(marked, place).expanded(AROUND);
		auto words = juce::Rectangle<int>(WORDS_WIDTH, WORDS_HEIGHT).withCentre(button.getCentre()).withY(button.getBottom());
		if (words.getBottom() > over->getHeight())
			words.setY(button.getY() - WORDS_HEIGHT);
		words.setX(juce::jlimit(0, juce::jmax(0, over->getWidth() - WORDS_WIDTH), words.getX()));
		const auto all = button.getUnion(words);
		if (const auto here = button - all.getPosition(); getBounds() != all || frame != here)
		{
			frame = here;
			setBounds(all);
			repaint();
		}
	}
	setVisible(shown);
	if (std::exchange(bright, lit) != lit)
		repaint();
}

void LearnMark::paint(juce::Graphics &g)
{
	const auto amber = juce::Colour(ui::palette().amber);
	g.setColour(amber.withMultipliedAlpha(bright ? 1.0f : 0.3f));
	g.drawRoundedRectangle(frame.toFloat().reduced(0.5f * LINE), CORNER, LINE);
	auto words = getLocalBounds();
	words = frame.getY() > 0 ? words.removeFromTop(WORDS_HEIGHT) : words.removeFromBottom(WORDS_HEIGHT);
	words = words.withSizeKeepingCentre(WORDS_WIDTH, WORDS_HEIGHT);
	g.setColour(juce::Colour(ui::palette().obsidian));
	g.fillRoundedRectangle(words.toFloat(), 0.5f * WORDS_HEIGHT);
	g.setColour(amber);
	g.setFont(juce::FontOptions(ui::Typography{}.regular, juce::Font::bold));
	g.drawFittedText("Hit a pad", words, juce::Justification::centred, 1, 0.8f);
}
