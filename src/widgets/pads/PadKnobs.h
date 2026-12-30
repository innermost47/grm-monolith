// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include "widgets/knobs/ParamKnob.h"

// The blow of one pad: how far out it lands, how strong, with how firm a hand; and, apart, how loud it is in the mix. The same on
// the page of a drum and in the window of a step.
class PadKnobs final : public juce::Component
{
public:
	PadKnobs(UiContext &context, int module);
	void show(int pad);
	void rebuild(); // the pad plays the stroke it was built with
	juce::String idOf(const char *what) const; // of the pad that is shown
	static constexpr int HEIGHT = 88;

	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	std::unique_ptr<ParamKnob> knob(const char *what, const char *caption, const char *tip, std::function<juce::String(double)> text = {});
	UiContext &ui;
	const int module;
	int pad = -1;
	std::unique_ptr<ParamKnob> place, force, hardness, gain;
	juce::Rectangle<int> mix; // the line that sets the mix apart from the stroke
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PadKnobs)
};
