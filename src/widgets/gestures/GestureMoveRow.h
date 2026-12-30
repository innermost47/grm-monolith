// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/gestures/GestureRoute.hpp"
#include "widgets/shell/IconButton.h"
#include "widgets/knobs/ParamKnob.h"

// One thing a gesture moves: whose knob it is, its name, how much of the gesture it takes and which way, and a cross to let it go.
class GestureMoveRow final : public juce::Component
{
public:
	GestureMoveRow(UiContext &context, int module, int slot, int route);
	void paint(juce::Graphics &g) override;
	void resized() override;

	static constexpr int HEIGHT = 36, LOW = 28; // at ease, and squeezed

private:
	const instrument::GestureRoute held;
	const juce::String name;
	const std::string icon;
	ParamKnob amount;
	IconButton drop;
	juce::Rectangle<int> text;
};
