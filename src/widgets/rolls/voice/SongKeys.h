// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/knobs/ParamSwitch.h"

// How the keys that sing the words of the page go from one syllable to the next.
class SongKeys final : public juce::Component
{
public:
	SongKeys(UiContext &context, int module);
	void refresh();
	bool sing() const { return sings; }

	void paint(juce::Graphics &g) override;
	void resized() override;
	static constexpr int HEIGHT = 82; // px

private:
	UiContext &ui;
	const int module;
	ParamSwitch ties, rests;
	bool sings = false;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SongKeys)
};
