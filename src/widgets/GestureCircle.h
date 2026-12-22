// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "MusicianView.h"

// The players around each other, joined by ribbons as wide as they shake one another.
class GestureCircle final : public juce::Component, private FrameClock::Listener
{
public:
	explicit GestureCircle(UiContext &context);
	~GestureCircle() override;
	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	void frame(double elapsedSeconds) override;
	juce::Point<float> centreOf(int module) const;

	struct Ribbon
	{
		int from, to;
		juce::RangedAudioParameter *parameter;
		float shown = -1.0f;
	};
	UiContext &ui;
	std::vector<std::unique_ptr<MusicianView>> players;
	std::vector<Ribbon> ribbons;
	std::vector<juce::String> captions;
	int selected = -1;
};
