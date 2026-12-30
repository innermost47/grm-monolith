// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "widgets/bodies/BodyMotion.h"
#include "widgets/modules/ModulePowerSwitch.h"
#include "widgets/mix/PeakHold.h"

// A module of the Overview folded into a column: its switch, its letter, its drawing upright, its name along the edge and, when it
// is on, what it sounds. A click opens its card.
class ModuleFold final : public juce::Component, public juce::SettableTooltipClient, private FrameClock::Listener
{
public:
	ModuleFold(UiContext &context, int module);
	~ModuleFold() override;

	std::function<void()> onOpen;
	ModulePowerSwitch &getPower() { return power; }

	void paint(juce::Graphics &g) override;
	void resized() override;
	void mouseUp(const juce::MouseEvent &e) override;

	static constexpr int WIDTH = 64;

private:
	void frame(double elapsedSeconds) override;
	bool isOn() const;
	void refresh();

	UiContext &ui;
	const int module;
	ModulePowerSwitch power;
	BodyMotion motion;
	std::array<PeakHold, 2> sides;
	bool clips = false;
	juce::String instrument;
	int shown = -1; // the version of the names
	juce::Rectangle<float> disc, drawing, name, meter;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModuleFold)
};
