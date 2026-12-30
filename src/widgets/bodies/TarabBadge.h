// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/knobs/ParamWatch.h"
#include "widgets/shell/UiContext.h"

// What the sympathetic strings of a module are tuned to, in a few words: their raga and its Sa, or that they are off. A click opens
// their page.
class TarabBadge final : public juce::TextButton, private FrameClock::Listener
{
public:
	TarabBadge(UiContext &context, int module);
	~TarabBadge() override;

	static constexpr int HEIGHT = 18; // px

private:
	void paintButton(juce::Graphics &g, bool over, bool down) override;
	void frame(double elapsedSeconds) override;
	juce::String words() const;
	int read(const juce::String &suffix) const;

	UiContext &ui;
	const juce::String prefix;
	ParamWatch watch;
};
