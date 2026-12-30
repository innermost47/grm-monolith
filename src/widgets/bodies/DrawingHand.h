// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "models/bodies/TouchLine.hpp"
#include "core/drums/DrumKit.h"
#include "widgets/shell/UiContext.h"
#include "widgets/keys/HeldKey.h"

// The hand that plays a body on its own drawing: a string sounds where it is touched, a hand that goes across them sounds each
// one, a head answers with the stroke that lands there. A body whose pitch comes from its keys repeats the last note it gave.
class DrawingHand
{
public:
	using Lines = std::vector<ui::TouchLine>;

	DrawingHand(UiContext &context, int module);

	// The line it would play from there, -1 when the drawing has none.
	int nearest(const Lines &lines, juce::Point<float> place) const;
	void touch(const Lines &lines, juce::Point<float> place);
	void sweep(const Lines &lines, juce::Point<float> place); // to there, from where it was last
	void leave();
	void listen(float hz); // what the module sounds, 0 for nothing

private:
	bool plays(const ui::TouchLine &line) const;
	void pluck(const ui::TouchLine &line, float share);
	void press(int key, const instrument::StepTouch &touch);
	int keyOf(double hz) const; // the key that gives it, with the octave and the Tune of the module
	float knob(const juce::String &suffix) const;

	UiContext &ui;
	const int module;
	const juce::String prefix;
	const instrument::DrumKit kit;
	std::vector<std::unique_ptr<HeldKey>> fingers;
	juce::Point<float> last;
	int note; // the last one the module gave
	bool down = false;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DrawingHand)
};
