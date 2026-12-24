// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include "DrumKit.h"
#include "ParamKnob.h"
#include "ParamMenu.h"

// What one pad plays: which stroke of the drum, how far out it lands, how strong, with how firm a hand; and, apart, how loud it is
// in the mix. One button gives it back the stroke it was built with, another does so for every pad.
class PadSettings final : public juce::Component
{
public:
	PadSettings(UiContext &context, int module);
	void show(int pad);
	static constexpr int HEIGHT = 164;

	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	juce::String nameOf(int choice) const;
	juce::String idOf(const char *what) const;
	std::unique_ptr<ParamKnob> knob(const char *what, const char *caption, const char *tip, std::function<juce::String(double)> text = {});
	UiContext &ui;
	const int module;
	const DrumKit kit;
	int pad = -1;
	std::unique_ptr<ParamMenu> stroke;
	std::unique_ptr<ParamKnob> place, force, hardness, gain;
	juce::TextButton built{"As built"}, all{"All as built"}, heard{"Hear"};
	juce::Rectangle<int> title, mix; // the line that sets the mix apart from the stroke
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PadSettings)
};
