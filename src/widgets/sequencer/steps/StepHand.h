// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/sequencer/StepState.hpp"
#include "core/drums/DrumKit.h"
#include "widgets/shell/UiContext.h"

// Where the steps of a track strike the body of its module and how hard, from 0 to 1, as the interface draws and writes them.
class StepHand
{
public:
	StepHand(UiContext &context, int module);

	const instrument::DrumKit &kit() const { return drum; }
	float knob() const { return position->load(); } // where the module strikes, that a step may follow

	float strike(const instrument::StepState &step) const; // on a drum, where the hand lands
	float strike(int key) const; // the same, of a step that would only have this note
	void strikeAt(instrument::StepState &step, float place) const;
	static float hardness(const instrument::StepState &step);

private:
	const instrument::DrumKit drum;
	const std::atomic<float> *position;
};
