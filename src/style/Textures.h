// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>

// The light veils of matter laid over the flat colours: cloth on the panels, wood on what is made of it.
// Each is drawn once from noise, repeats without a seam, and is shared by every window.
class Textures
{
public:
	static const Textures &getInstance();

	const juce::Image &cloth() const { return clothImage; }
	const juce::Image &wood() const { return woodImage; }

	// Fills the current clip region, over what is already painted.
	static void lay(juce::Graphics &g, const juce::Image &texture, float strength = 1.0f);
	// Any form of `colour` with a veil on it; then a rounded panel.
	static void fillPath(juce::Graphics &g, const juce::Path &path, juce::Colour colour, const juce::Image &texture);
	static void fillPanel(juce::Graphics &g, juce::Rectangle<float> bounds, juce::Colour colour, const juce::Image &texture, float corner);

private:
	Textures();

	juce::Image clothImage, woodImage;
};
