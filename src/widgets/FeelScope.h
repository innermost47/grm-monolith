// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "FrameClock.h"
#include "IconButton.h"
#include "UiContext.h"
#include "../core/FeelHistory.h"

// The energy of the last seconds: every source in its colour, as visible as it is listened to, what they become together, and under
// it the momentum they left. A button keeps it still.
class FeelScope final : public juce::Component, private FrameClock::Listener
{
public:
	explicit FeelScope(UiContext &context);
	~FeelScope() override;
	void paint(juce::Graphics &g) override;
	void resized() override;
	std::int64_t shownEnd() const { return end; }
	int accompanist() const; // whose energy is drawn: the chosen module if it follows, else the ensemble

private:
	void frame(double) override;
	float across(std::int64_t at) const { return plot.getRight() - static_cast<float>(end - 1 - at) * plot.getWidth() / (instrument::FeelHistory::COLUMNS - 2); }
	float height(float share) const { return plot.getBottom() - share * plot.getHeight(); }
	juce::Colour colourOf(int source) const;
	juce::String nameOf(int source) const;
	void drawSource(juce::Graphics &g, int source) const;
	void drawEnergy(juce::Graphics &g) const;
	void drawLegend(juce::Graphics &g) const;

	UiContext &ui;
	const instrument::FeelHistory &history;
	juce::TextButton follow{"Follow"};
	juce::Rectangle<float> plot;
	std::vector<instrument::FeelHistory::Moment> moments; // those on display, the oldest first
	std::int64_t end = -1, begin = 0;
	int shown = -1;
};
