// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>

// The round button that records the master: a drop of red, a square while it runs. Larger than the one that records notes, and alone.
class RecordButton final : public juce::Button
{
public:
	RecordButton();
	void show(bool recording);

private:
	void paintButton(juce::Graphics &g, bool over, bool down) override;
};
