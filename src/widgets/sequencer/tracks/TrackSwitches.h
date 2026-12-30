// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/shell/IconButton.h"
#include "widgets/modules/ModuleControlWatcher.h"
#include "widgets/shell/UiContext.h"

// Starts, silences and arms one track, wherever it is shown: play or stop at the next bar, solo, mute, record.
class TrackSwitches final : public juce::Component, private FrameClock::Listener
{
public:
	TrackSwitches(UiContext &context, int module);
	~TrackSwitches() override;

	std::function<void()> onPhrase;
	static constexpr int COUNT = 5;
	static int widthFor(int side);
	void resized() override;

private:
	void frame(double elapsedSeconds) override;
	void start(); // or stop
	void turn(std::atomic<bool> &on);
	void refresh();
	bool rolling() const; // the transport

	UiContext &ui;
	const int module;
	instrument::SequencerData &data;
	IconButton launch, solo, mute, arm, phrase;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TrackSwitches)
};
