// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/sequencer/SequencerData.h"
#include "widgets/shell/IconButton.h"
#include "widgets/shell/UiContext.h"

// The beats of the bar as dots, the first one larger, and the click that marks them; inside a host only the dots.
class MetronomeView final : public juce::Component, private FrameClock::Listener
{
public:
	explicit MetronomeView(UiContext &context);
	~MetronomeView() override;
	void paint(juce::Graphics &g) override;
	void resized() override;

	static constexpr int WIDTH = 128;

private:
	void frame(double elapsedSeconds) override;
	UiContext &ui;
	instrument::SequencerData &data;
	std::unique_ptr<IconButton> click;
	int shownBeat = -1, shownBeats = 0;
};
