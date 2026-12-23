// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include "DrumKit.h"
#include "ParamKnob.h"
#include "ParamMenu.h"

// What one pad plays: which stroke of the drum, how far out it lands, how hard. One button gives it back the stroke it was
// built with, another does so for every pad.
class PadSettings final : public juce::Component
{
public:
	PadSettings(UiContext &context, int module);
	void show(int pad);
	static constexpr int HEIGHT = 156;

	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	juce::String nameOf(int choice) const;
	UiContext &ui;
	const int module;
	const DrumKit kit;
	int pad = -1;
	std::unique_ptr<ParamMenu> stroke;
	std::unique_ptr<ParamKnob> place, force;
	juce::TextButton built{"As built"}, all{"All as built"}, heard{"Hear"};
	juce::Rectangle<int> title;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PadSettings)
};
