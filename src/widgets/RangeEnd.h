// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "ParamControl.h"

// One end of a range (ParamRange): a parameter pulled up and down, that the range draws. It only takes the mouse where it is the nearest.
class RangeEnd final : public ParamControl
{
public:
	RangeEnd(UiContext &context, const juce::String &parameterId, juce::Colour accent);

	juce::Slider &getSlider() { return slider; }
	double value() const { return slider.getValue(); }
	bool asks() const { return isBeingLearned() && ui.blink; } // for its controller
	std::function<bool(int y)> isNearest;
	std::function<double(double)> bound; // what the hand may ask, held where the other end lets it

	bool hitTest(int, int y) override { return isNearest == nullptr || isNearest(y); }
	void resized() override;

private:
	struct Pull final : juce::Slider
	{
		explicit Pull(RangeEnd &one) : end(one) {}
		double snapValue(double wanted, DragMode) override { return end.bound ? end.bound(wanted) : wanted; }
		RangeEnd &end;
	};
	juce::Rectangle<int> captionBounds() const override { return {}; }

	Pull slider{*this};
	juce::AudioProcessorValueTreeState::SliderAttachment link;
};
