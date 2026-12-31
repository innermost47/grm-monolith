// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "models/sequencer/StepTouch.hpp"
#include "widgets/shell/UiContext.h"

// The fingers the window puts on the mouth keys of one module: a consonant of the table, or a vowel of the map, as the piano would play them.
class MouthFingers final : private FrameClock::Listener
{
public:
	MouthFingers(UiContext &context, int module);
	~MouthFingers() override;

	void hold(int consonant); // of SpokenSounds, until let go
	void open(instrument::VowelSpot at); // a vowel anywhere, that a finger then drags
	void letGo(); // a consonant opens on a short vowel, or it could hardly be told from another
	void leave(); // all of them, now

private:
	void frame(double elapsedSeconds) override;
	void press(int key, const instrument::StepTouch &touch);

	UiContext &ui;
	const int module;
	std::vector<int> down;
	bool shut = false;
	double left = 0.0; // s, of that short vowel
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MouthFingers)
};
