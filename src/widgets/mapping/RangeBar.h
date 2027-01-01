// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <functional>

// How far a control moves a parameter: two ends to pull, an arrow for the way it goes, and where the parameter is now.
class RangeBar final : public juce::Component, public juce::SettableTooltipClient
{
public:
	struct Range
	{
		float low = 0.0f, high = 1.0f; // of the travel
		bool reversed = false;
		bool operator==(const Range &o) const { return low == o.low && high == o.high && reversed == o.reversed; }
	};
	RangeBar(const juce::String &name, juce::Colour colour);
	~RangeBar() override;

	void show(const Range &range);
	void place(float now); // of the parameter
	std::function<void(const Range &)> onPull;
	std::function<void(bool held)> onHold; // a hand has it: what it does is one gesture

	void paint(juce::Graphics &g) override;
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseDrag(const juce::MouseEvent &e) override;
	void mouseUp(const juce::MouseEvent &e) override;
	void mouseDoubleClick(const juce::MouseEvent &) override; // the whole travel

private:
	enum class End { None, Low, High };
	float xOf(float share) const;
	float shareAt(float x) const;
	void hold(bool held);
	const juce::Colour colour;
	Range shown;
	float now = 0.0f;
	End pulled = End::None;
	bool undecided = false; // the two ends are at the same place: the first move says which one it is
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RangeBar)
};
