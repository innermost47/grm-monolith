// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/shell/UiContext.h"

// The movement of a gesture and where it stands now. A click offers the other movements.
class WaveView final : public juce::Component, public juce::SettableTooltipClient, private FrameClock::Listener
{
public:
	WaveView(UiContext &context, int module, int slot);
	~WaveView() override;

	void paint(juce::Graphics &g) override;
	void mouseDown(const juce::MouseEvent &e) override;

private:
	void frame(double elapsedSeconds) override;
	juce::Point<float> at(double phase, double turns) const;

	UiContext &ui;
	const int module, slot;
	const juce::String id;
	float dot = -1.0f;
	int shape = -1;
	float depth = -1.0f;
	bool aimed = false;
};
