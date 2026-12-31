// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "models/rolls/RollKind.hpp"

// A roll to choose, in few words: its icon, and its name where there is room for it.
class RollPill final : public juce::Button
{
public:
	RollPill(instrument::RollKind kind, juce::Colour ink);

	int widthFor(bool named) const;
	void setNamed(bool wanted);

private:
	void paintButton(juce::Graphics &g, bool highlighted, bool down) override;

	const instrument::RollInfo &info;
	const juce::Colour ink;
	bool named = true;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RollPill)
};
