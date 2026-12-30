// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/feel/FeelInput.hpp"
#include "widgets/shell/UiContext.h"

// What Feel hears of an audio input now, by its four knobs.
class InputHearing
{
public:
	InputHearing(UiContext &context, int strip);
	bool connected() const { return source->load() >= 0.5f; }
	float level() const; // the peak that fades; 0 without a source
	float tint() const;	 // how bright it sounds, -1 to 1
	instrument::FeelInput law() const;
	float effort() const { return law().effort(level(), tint()); } // 0 to 1

private:
	UiContext &ui;
	const int strip;
	const std::atomic<float> *source, *sensitivity, *threshold, *curve, *tone;
};
