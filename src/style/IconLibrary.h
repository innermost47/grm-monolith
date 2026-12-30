// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <array>
#include <map>
#include <string>
#include "models/window/ui.hpp"

using namespace ui;

class IconLibrary
{
public:
	static const IconLibrary& getInstance();
	void draw(juce::Graphics& g, IconId id, juce::Rectangle<float> area, juce::Colour colour) const;
	bool isLoaded(IconId id) const;

	// Icons of choice parameters (see ChoiceIconSet), addressed by their file name.
	void draw(juce::Graphics& g, const std::string& file, juce::Rectangle<float> area, juce::Colour colour) const;
	bool isLoaded(const std::string& file) const;
	const Icon* find(const std::string& file) const
	{
		const auto found = choiceIcons.find(file);
		return found != choiceIcons.end() ? &found->second : nullptr;
	}

private:
	IconLibrary();

	static Icon load(const char* file);
	static juce::Rectangle<float> readCanvas(const juce::XmlElement& svg);
	static void drawIcon(juce::Graphics& g, const Icon& icon, juce::Rectangle<float> area, juce::Colour colour);
	const Icon& get(IconId id) const;

	std::array<Icon, ICON_COUNT> icons;
	std::map<std::string, Icon> choiceIcons;
};
