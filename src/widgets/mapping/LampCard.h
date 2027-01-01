// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/midi/lights/PadLights.h"
#include "widgets/knobs/NumberDrag.h"
#include "widgets/mapping/LampMenu.h"
#include "widgets/shell/UiContext.h"

// What a controller is sent for a pad to light up: a message the artist can write, and the value each module gives it.
class LampCard final : public juce::Component
{
public:
	LampCard(UiContext &context, const juce::String &device);

	const juce::String &getDevice() const { return device; }
	void follow(); // at every frame
	static constexpr int HEIGHT = 296;

	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	instrument::PadLights &lights() const;
	void give(const instrument::PadLamp &lamp);
	void write(bool dark); // what was typed, if it is a message
	void tell();
	juce::String said() const;

	UiContext &ui;
	const juce::String device;
	LampMenu menu;
	juce::TextEditor on, off;
	NumberDrag first{"First pad"};
	std::array<std::unique_ptr<NumberDrag>, instrument::NUM_MODULES + 1> values;
	instrument::PadLamp shown;
	int from = 0; // what a number was when it was taken
	bool pulling = false;
	juce::String told;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LampCard)
};
