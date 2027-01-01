// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "models/rolls/RollKind.hpp"

// One way of writing a phrase: what it looks like, its name, what it is for, and the button that takes it.
class RollCard final : public juce::Component
{
public:
	explicit RollCard(instrument::RollKind kind);
	void show(juce::Colour ink, bool taken, const char *refusal); // refusal: why it cannot be taken here, "" when it can
	std::function<void()> onTake;

	void paint(juce::Graphics &g) override;
	void resized() override;
	static constexpr int LOWEST = 58, NARROWEST = 138; // px: its name and its button, one under the other

private:
	void lieDown(juce::Rectangle<int> area); // the picture beside the words, in a lane that is not high
	const instrument::RollKind kind;
	juce::Colour ink;
	juce::TextButton take;
	juce::Rectangle<int> picture, name, text;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RollCard)
};
