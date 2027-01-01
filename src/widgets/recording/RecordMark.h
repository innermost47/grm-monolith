// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/shell/UiContext.h"

// Under the name of the master: a red drop and the time, as long as a take or a film is made, whatever else is on the screen. When a take
// stopped by itself, it says so until the master is looked at.
class RecordMark final : public juce::Component, private FrameClock::Listener
{
public:
	explicit RecordMark(UiContext &context);
	~RecordMark() override;
	bool shows() const { return text.isNotEmpty(); }
	const juce::String &getText() const { return text; }
	std::function<void()> onChange; // it has something to say, or nothing any more

	void paint(juce::Graphics &g) override;

private:
	void frame(double elapsedSeconds) override;
	UiContext &ui;
	juce::String text;
};
