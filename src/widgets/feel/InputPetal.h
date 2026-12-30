// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/feel/FeelPetal.h"
#include "widgets/feel/InputHearing.h"

// The petal of an audio input: from its level to the effort Feel hears. Its four knobs shape it, and it lives even while the song rests.
class InputPetal final : public FeelPetal
{
public:
	InputPetal(UiContext &context, int strip);

private:
	FeelAnswer answer() override;
	bool sound(double elapsedSeconds) override { return figure.sound(ear.effort(), elapsedSeconds); }
	float struckNow() const override { return ear.effort(); }
	bool strikes(double elapsedSeconds) override;

	const InputHearing ear;
	instrument::light::PetalCurve heard;
	std::optional<instrument::FeelInput> drawn; // the law it was drawn for
	float shade = 0.0f, before = 0.0f;			// and the tint; how high the input stood on the last refresh
	double since = 1.0;							// s, since the last stroke
};
