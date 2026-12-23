// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <optional>
#include "../models/ui.hpp"

using namespace ui;

class IconButton : public juce::Button
{
public:
	enum class Behaviour
	{
		momentary,
		toggle
	};

	struct LookAndFeelMethods
	{
		virtual ~LookAndFeelMethods() = default;
		virtual void drawIconButton(juce::Graphics& g, IconButton& button, bool shouldDrawButtonAsHighlighted,
			bool shouldDrawButtonAsDown) = 0;
	};

	IconButton(ui::IconId icon, const juce::String& tooltip, Behaviour behaviour = Behaviour::momentary,
		std::optional<ui::IconId> iconWhenOn = std::nullopt);

	ui::IconId getShownIcon() const;
	bool isLit() const { return waiting ? lit : getToggleState(); }
	// What it asked for comes later: until then it shows what is coming, and `nowLit` makes it blink.
	void setWaiting(bool isWaiting, bool nowLit);

protected:
	void paintButton(juce::Graphics& g, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

private:
	ui::IconId icon;
	std::optional<ui::IconId> iconWhenOn;
	bool waiting = false, lit = false;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(IconButton)
};
