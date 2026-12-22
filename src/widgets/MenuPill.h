// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <string>

// A soft button that opens a list: an icon, what is chosen, a caret.
class MenuPill : public juce::Button
{
public:
	explicit MenuPill(const juce::String &name);

	void setChoice(const juce::String &text, const std::string &iconFile = {});
	void setInk(juce::Colour colour);
	const juce::String &getChoice() const { return choice; }

	// An icon of the library for a line of a menu.
	static std::unique_ptr<juce::Drawable> menuIcon(const std::string &iconFile);

protected:
	void paintButton(juce::Graphics &g, bool highlighted, bool down) override;

private:
	juce::String choice;
	std::string icon;
	juce::Colour ink;
};
