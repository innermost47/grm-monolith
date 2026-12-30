// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "widgets/knobs/AnalogSwitch.h"
#include "widgets/rolls/phrase/PhraseSheet.h"
#include "widgets/knobs/Segments.h"
#include "widgets/knobs/ValueKnob.h"

// The grid the played notes of a phrase are brought to, and how much of the hand it leaves. The phrase follows while it is set,
// and gives back what was played.
class QuantizePanel final : public juce::Component
{
public:
	explicit QuantizePanel(PhraseSheet &sheet);

	static juce::String nameOf(const instrument::Quantize &grid); // in a few letters
	void refresh(); // the phrase changed

	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	void change(const std::function<void(instrument::Quantize &)> &how);
	void prepare(AnalogSwitch &lever, const juce::String &name, const juce::String &help, bool instrument::Quantize::*what);

	PhraseSheet &sheet;
	Segments grid;
	ValueKnob strength, swing;
	AnalogSwitch triplets, ends;
	juce::Rectangle<int> note, tripletsName, endsName;
};
