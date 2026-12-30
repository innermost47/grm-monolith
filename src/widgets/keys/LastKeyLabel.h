// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "widgets/shell/UiContext.h"

// The last key that came in, with where it came from: one hits a pad, and reads its channel.
class LastKeyLabel final : public juce::Component, private FrameClock::Listener
{
public:
	explicit LastKeyLabel(UiContext &context);
	~LastKeyLabel() override;
	juce::String getText() const;
	void paint(juce::Graphics &g) override;

private:
	void frame(double elapsedSeconds) override;
	UiContext &ui;
	juce::String shown;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LastKeyLabel)
};
