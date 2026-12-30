// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/bodies/BodyFigure.h"

// What a body sends for the same push on its bridge, from its lowest notes to its highest, and the partials that sound now
// where they stand on it. Under the mouse, the note of the nearest peak.
class ResponseView final : public juce::Component, public juce::SettableTooltipClient, private FrameClock::Listener
{
public:
	ResponseView(UiContext &context, int module);
	~ResponseView() override;

	void paint(juce::Graphics &g) override;
	void resized() override;
	void mouseMove(const juce::MouseEvent &e) override;
	void mouseExit(const juce::MouseEvent &e) override;

private:
	void frame(double elapsedSeconds) override;
	void draw(); // the curve
	float xOf(double hz) const;
	float yOf(double pressure) const;
	double hzAt(float x) const;

	UiContext &ui;
	const int module;
	BodyFigure figure;
	juce::Path curve, under;
	juce::Rectangle<float> field;
	double pointed = 0.0; // Hz, of the peak under the mouse; 0 for none
	bool lit = false;
};
