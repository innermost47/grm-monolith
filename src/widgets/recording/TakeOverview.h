// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "core/recording/TakeSession.h"
#include "widgets/recording/TakeInk.h"

// The whole take in one line, and what of it is in sight below: a hand on it moves the view.
class TakeOverview final : public juce::Component, public juce::SettableTooltipClient
{
public:
	explicit TakeOverview(instrument::TakeSession &session);
	void follow(); // the playhead

	void paint(juce::Graphics &g) override;
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseDrag(const juce::MouseEvent &e) override;
	void mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &wheel) override;

private:
	TakeInk::Frames frames() const;
	instrument::TakeSession &take;
	std::int64_t held = 0; // from the start of the view to the hand
	int drawn = -1;		   // px, the playhead
};
