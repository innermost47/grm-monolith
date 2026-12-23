// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include <cmath>
#include <cstdio>
#include <JuceHeader.h>
#include "style/BrushArc.h"
#include "style/BrushStroke.h"

// The brush gives a hand to the drawings; what they tell stays exact, and a stroke is one plain colour.
int main()
{
	bool passed = true;
	const auto check = [&passed](bool right, const char *what)
	{
		std::printf("  [%s] %s\n", right ? "ok" : "FAIL", what);
		passed &= right;
	};
	const auto ink = [](const juce::Path &path)
	{
		juce::Image sheet(juce::Image::ARGB, 200, 200, true);
		{
			juce::Graphics g(sheet);
			g.setColour(juce::Colours::white);
			g.fillPath(path);
		}
		double sum = 0.0;
		for (int y = 0; y < 200; ++y)
			for (int x = 0; x < 200; ++x)
				sum += sheet.getPixelAt(x, y).getFloatAlpha();
		return sum;
	};

	const BrushArc dial{{100.0f, 100.0f}, 60.0f, 54.0f, 3.6f, 9.0f};
	bool grows = true;
	double last = 0.0;
	for (int i = 0; i <= 20; ++i)
	{
		const float share = static_cast<float>(i) / 20.0f;
		const double now = ink(dial.stroke(share));
		grows &= now > last && dial.stroke(share).contains(dial.at(share));
		last = now;
	}
	check(grows, "the stroke of a knob takes more ink as the value rises, and ends on it");
	bool plain = true;
	for (int i = 1; i < 100; ++i)
		for (const float away : {-0.8f, -0.4f, 0.0f, 0.4f, 0.8f})
			plain &= dial.stroke(1.0f).contains(dial.at(static_cast<float>(i) / 100.0f, away * dial.radius * (0.03f + 0.17f * static_cast<float>(i) / 100.0f)));
	check(plain, "it leaves no bare paper inside");

	const auto half = [&](float share) { return dial.stroke(share, 0.5f); };
	check(half(0.8f).contains(dial.at(0.8f)) && half(0.8f).contains(dial.at(0.6f)) && !half(0.8f).contains(dial.at(0.4f)) && half(0.2f).contains(dial.at(0.2f)) && !half(0.2f).contains(dial.at(0.6f)) && std::abs(ink(half(0.8f)) / ink(half(0.2f)) - 1.0) < 0.1,
		"a value that goes both ways is drawn from the middle, alike on both sides");

	const auto line = BrushStroke::line({20.0f, 50.0f}, {180.0f, 50.0f}, 12.0f).getBounds();
	check(std::abs(line.getX() - 20.0f) < 0.1f && std::abs(line.getRight() - 180.0f) < 0.1f && line.getHeight() < 13.5f && line.getHeight() > 9.0f, "a stroke starts and stops where it is told");
	bool full = true;
	for (int seed = 0; seed < 8; ++seed)
		full &= std::abs(ink(BrushStroke::drop({100.0f, 100.0f}, 20.0f, seed)) / (juce::MathConstants<double>::pi * 400.0) - 1.0) < 0.03;
	check(full, "a drop has the size of its circle");

	juce::Path room;
	room.addEllipse(30.0f, 30.0f, 140.0f, 140.0f);
	const auto ring = BrushStroke::around(room, 6.0f);
	check(!ring.contains(100.0f, 100.0f) && ink(ring) > 440.0 * 1.3 && ink(ring) < 440.0 * 6.0, "the nib goes around a shape and leaves it empty");
	juce::Path flat;
	flat.startNewSubPath(10.0f, 80.0f);
	flat.lineTo(190.0f, 80.0f);
	const auto written = BrushStroke::along(flat, 5.0f).getBounds();
	check(written.getX() < 11.0f && written.getRight() > 185.0f && std::abs(written.getCentreY() - 80.0f) < 0.1f, "a flat curve is written over its whole length");
	std::printf(passed ? "PASS\n" : "FAIL\n");
	return passed ? 0 : 1;
}
