// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "Curtain.h"
#include <cmath>
#include "../../models/ui.hpp"
#include "../../style/Skins.h"
#include "../../style/Textures.h"

namespace
{
	constexpr int FOLDS = 15; // of one cloth
	constexpr int SEED = 1912;
	constexpr double SECONDS = 1.3; // to part
	constexpr float DEEPEST = 0.80f, HIGHEST = 0.42f; // how dark the cloth is, in a fold and on its crest
	constexpr float FOOT = 0.45f;					  // the dark at the bottom
}

Curtain::Curtain()
{
	setName("Curtain");
	setInterceptsMouseClicks(false, false);
	setOpaque(true);
}

// Woven once for a size: parting only gathers it.
void Curtain::resized()
{
	const int width = (getWidth() + 1) / 2;
	if (width <= 0 || getHeight() <= 0)
		return;
	left = juce::Image(juce::Image::RGB, width, getHeight(), false);
	juce::Graphics g(left);
	const auto cloth = juce::Colour(ui::moduleColour(0)), night = juce::Colour(ui::palette().obsidian);
	juce::Random random(SEED);
	juce::Array<float> edges{0.0f};
	for (int i = 0; i < FOLDS; ++i)
		edges.add(edges.getLast() + 0.6f + 0.8f * random.nextFloat());
	for (int x = 0, fold = 0; x < width; ++x)
	{
		const float at = edges.getLast() * static_cast<float>(x) / static_cast<float>(width);
		while (fold + 1 < FOLDS && at >= edges[fold + 1])
			++fold;
		const float within = (at - edges[fold]) / (edges[fold + 1] - edges[fold]);
		const float crest = std::pow(std::sin(juce::MathConstants<float>::pi * within), 1.4f);
		g.setColour(cloth.interpolatedWith(night, DEEPEST + (HIGHEST - DEEPEST) * crest));
		g.fillRect(x, 0, 1, getHeight());
	}
	Textures::lay(g, Textures::getInstance().cloth());
	const auto tall = static_cast<float>(getHeight());
	g.setGradientFill({night.withAlpha(0.0f), 0.0f, tall * 0.4f, night.withAlpha(FOOT), 0.0f, tall, false});
	g.fillAll();
}

void Curtain::advance(double seconds)
{
	if (!parting || !isVisible())
		return;
	setOpaque(false);
	open = juce::jmin(1.0f, open + static_cast<float>(seconds / SECONDS));
	setVisible(open < 1.0f);
	repaint();
}

void Curtain::paint(juce::Graphics &g)
{
	const float gone = open * open * (3.0f - 2.0f * open);
	const float gathered = 1.0f - gone;
	if (left.isNull() || gathered <= 0.0f)
		return;
	g.setImageResamplingQuality(juce::Graphics::lowResamplingQuality);
	g.drawImageTransformed(left, juce::AffineTransform::scale(gathered, 1.0f));
	g.drawImageTransformed(left, juce::AffineTransform::scale(-gathered, 1.0f).translated(static_cast<float>(getWidth()), 0.0f));
}
