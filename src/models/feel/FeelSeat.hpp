// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <JuceHeader.h>

// Where each part of one block of the Feel view stands.
struct FeelSeat
{
	juce::Rectangle<int> mark, name, status, lever, player; // its letter, its name, how it is, its switch, who plays it
	juce::Justification aside = juce::Justification::centred;
	static constexpr int KNOBS = 6;
	std::array<juce::Rectangle<int>, KNOBS> knobs; // an input has one less

	juce::Rectangle<int> written() const { return mark.getUnion(name).getUnion(status); }
	juce::Rectangle<int> area() const
	{
		auto all = written().getUnion(lever).getUnion(player);
		for (const auto &knob : knobs)
			if (!knob.isEmpty())
				all = all.getUnion(knob);
		return all;
	}
	FeelSeat from(juce::Point<int> origin) const
	{
		auto moved = *this;
		for (auto *part : {&moved.mark, &moved.name, &moved.status, &moved.lever, &moved.player})
			*part -= origin;
		for (auto &knob : moved.knobs)
			knob -= origin;
		return moved;
	}
};
