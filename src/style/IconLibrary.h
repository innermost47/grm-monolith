// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <array>
#include "../models/ui.hpp"

using namespace ui;

class IconLibrary
{
public:
	static const IconLibrary& getInstance();
	void draw(juce::Graphics& g, IconId id, juce::Rectangle<float> area, juce::Colour colour) const;
	bool isLoaded(IconId id) const;

private:
	IconLibrary();

	static Icon load(const char* file);
	static juce::Rectangle<float> readCanvas(const juce::XmlElement& svg);
	const Icon& get(IconId id) const;

	std::array<Icon, ICON_COUNT> icons;
};
