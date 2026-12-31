// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/knobs/ParamSwitch.h"

// Whether the keys sing the words of the page, a key, a syllable, and how they go from one to the next.
class SongKeys final : public juce::Component
{
public:
	SongKeys(UiContext &context, int module);
	void refresh();
	bool sing() const { return keys.getToggleState(); }

	void paint(juce::Graphics &g) override;
	void resized() override;
	static constexpr int HEIGHT = 112; // px

private:
	UiContext &ui;
	const int module;
	juce::TextButton keys{"Keys sing the words"};
	ParamSwitch ties, rests;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SongKeys)
};
