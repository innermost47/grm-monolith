// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/shell/UiContext.h"
#include "core/midi/ScreenKeys.h"

// A key the window holds down, for one module or for all of them: one at a time, lifted by the next one, after a while, or when
// what pressed it goes away.
class HeldKey final : private FrameClock::Listener
{
public:
	static constexpr double SPEAKS = 0.3; // s, the time a flute or a bow needs to be heard

	explicit HeldKey(UiContext &context, int module = instrument::ScreenKeys::EVERYONE);
	~HeldKey() override;

	void press(int note, float velocity, double seconds = 0.0, const instrument::StepTouch &touch = {}); // 0: until it is lifted
	void slide(int note, float velocity); // the finger is on the next key before it leaves this one
	void lift();
	void letGo(double least); // lifts it once it has sounded that long, s
	void playOn(int module);  // from the next key on
	int note() const { return held; } // -1 for none

private:
	void frame(double elapsedSeconds) override;

	UiContext &ui;
	int player;
	int held = -1;
	double age = 0.0, until = 0.0; // s, 0: no end

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HeldKey)
};
