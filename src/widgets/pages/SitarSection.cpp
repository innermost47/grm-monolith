// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/pages/SitarSection.h"
#include "models/window/ui.hpp"

void SitarSection::paint(juce::Graphics &g)
{
	constexpr float WIDTH = 520.0f, HEIGHT = 156.0f, BRIDGE = 340.0f;
	if (getHeight() < 90)
		return;
	const auto &p = ui::palette();
	const float scale = juce::jmin(static_cast<float>(getWidth()) / WIDTH, static_cast<float>(getHeight()) / HEIGHT);
	g.addTransform(juce::AffineTransform::scale(scale));
	g.setColour(juce::Colour(p.charcoalLight));
	g.fillRoundedRectangle(20.f, 112.f, BRIDGE + 42.f, 14.f, 5.f);
	g.setColour(juce::Colour(p.coolGrey));
	for (int fret = 0; fret < 5; ++fret)
	{
		const float x = 50.f + static_cast<float>(fret) * 46.f;
		g.drawLine(x, 73.f, x, 112.f, 3.f);
		g.fillEllipse(x - 5.f, 68.f, 10.f, 10.f);
	}
	g.fillRoundedRectangle(BRIDGE - 73.f, 92.f, 50.f, 21.f, 4.f);
	g.fillRoundedRectangle(BRIDGE, 43.f, 58.f, 70.f, 5.f);
	g.setFont(juce::FontOptions(ui::Typography{}.regular));
	const auto wire = [&](float height, bool lower, juce::uint32 colour, const char *label)
	{
		const float stop = lower ? BRIDGE - 23.f : BRIDGE;
		g.setColour(juce::Colour(colour));
		g.drawLine(28.f, height, stop, lower ? height : 43.f, 2.f);
		g.fillEllipse(25.f, height - 3.f, 6.f, 6.f);
		g.drawText(label, juce::Rectangle<float>(BRIDGE + 74.f, height - 10.f, WIDTH - BRIDGE - 74.f, 20.f), juce::Justification::centredLeft);
	};
	wire(26.f, false, p.goldLight, "Chikari");
	wire(52.f, false, p.warmWhite, "Melody");
	wire(92.f, true, p.teal, "Tarab");
	g.setColour(juce::Colour(p.mediumGrey));
	for (const auto &[label, x] : {std::pair<const char *, float>{"Frets", 142.f}, {"Lower bridge", BRIDGE - 48.f}, {"Main bridge", BRIDGE + 42.f}})
		g.drawText(label, juce::Rectangle<float>(x - 50.f, 130.f, 100.f, 20.f), juce::Justification::centred);
}
