// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <functional>
#include "models/sequencer/LoopFace.hpp"
#include "widgets/feel/FeelOrnament.h"
#include "widgets/keys/Wheel.h"

// A loop drawn as the ring it is: it turns as it plays, a bar each part, the ones in sight brighter. A click on a part shows it.
// The ornament of the instrument turns inside, and wakes with Feel.
class LoopDial final : public juce::Component, public juce::SettableTooltipClient
{
public:
	LoopDial(UiContext &context, int module);

	void show(const instrument::LoopFace &face);
	const instrument::LoopFace &shown() const { return face; }
	juce::Point<float> placeOf(double share) const; // on the ring

	std::function<void(double share)> onPick;
	std::function<void(int way)> onTurn; // of the wheel
	std::function<void()> onMenu;

	const FeelOrnament &getOrnament() const { return ornament; }

	void paint(juce::Graphics &g) override;
	void resized() override;
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &wheel) override;

private:
	float radius() const;
	bool tells() const; // there is room for the bar
	void arc(juce::Graphics &g, double from, double to, float width, juce::Colour colour) const;

	const juce::Colour colour;
	instrument::LoopFace face;
	FeelOrnament ornament;
	Wheel turns;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LoopDial)
};
