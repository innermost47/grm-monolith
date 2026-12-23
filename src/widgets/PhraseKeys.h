// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <functional>
#include "PhraseRoll.h"

// The piano at the left of the notes, a key for each row: it names them, lights the one that sounds and plays under the
// mouse. The wheel moves the rows, with Ctrl it shows more or fewer.
class PhraseKeys final : public juce::Component, public juce::SettableTooltipClient
{
public:
	PhraseKeys(PhraseRoll &roll, PhraseSheet &sheet);

	std::function<void(int note, float velocity)> onPlay; // a velocity of 0 lifts the key
	void refresh();										  // once per refresh of the window
	juce::Rectangle<float> rowOf(int note) const;

	void paint(juce::Graphics &g) override;
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseDrag(const juce::MouseEvent &e) override;
	void mouseUp(const juce::MouseEvent &e) override;
	void mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &wheel) override;

private:
	void press(int note, float velocity);
	PhraseRoll &roll;
	PhraseSheet &sheet;
	int pressed = -1, sounding = -1;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PhraseKeys)
};
