// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <functional>
#include <optional>
#include "models/window/ui.hpp"
#include "widgets/shell/FrameClock.h"

using namespace ui;

class IconButton : public juce::Button, private FrameClock::Listener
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
	~IconButton() override;
	void watchStrikes(FrameClock &clock, const std::atomic<unsigned> &counter);
	float flashLevel() const;

	ui::IconId getShownIcon() const;
	bool isLit() const { return waiting ? lit : getToggleState(); }
	// What it asked for comes later: until then it shows what is coming, and `nowLit` makes it blink.
	void setWaiting(bool isWaiting, bool nowLit);
	// One of the least of its view: paler until the pointer is on it. (Component::setAlpha would redraw it through a layer of its own.)
	void setFaint(bool isFaint) { faint = isFaint; }
	bool isFaint() const { return faint; }

	std::function<void()> onMenu; // a right click opens it, and does not press the button
	std::function<juce::String()> moreTip; // said after the tooltip, as things are now
	juce::String getTooltip() override;
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseDrag(const juce::MouseEvent &e) override;
	void mouseUp(const juce::MouseEvent &e) override;

protected:
	void paintButton(juce::Graphics& g, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

private:
	void clicked() override;
	void flash(FrameClock &clock);
	void frame(double elapsedSeconds) override;
	FrameClock *clock = nullptr;
	const std::atomic<unsigned> *strikes = nullptr;
	unsigned seen = 0;
	double remaining = 0.0;
	ui::IconId icon;
	std::optional<ui::IconId> iconWhenOn;
	bool waiting = false, lit = false, faint = false, inMenu = false;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(IconButton)
};
