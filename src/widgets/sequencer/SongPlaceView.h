// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/sequencer/SequencerData.h"
#include "widgets/shell/UiContext.h"

// The bar and the beat the song has reached.
class SongPlaceView final : public juce::Component, private FrameClock::Listener
{
public:
	explicit SongPlaceView(UiContext &context);
	~SongPlaceView() override;
	void paint(juce::Graphics &g) override;
	juce::String text() const;

	static constexpr int WIDTH = 84;

private:
	void frame(double elapsedSeconds) override;
	UiContext &ui;
	const instrument::SequencerData &data;
	int shown = -1;
};
