// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <optional>
#include "../models/RangeView.hpp"
#include "RangeEnd.h"

// Two parameters in one control, how low and how high: a column filled from one to the other, the hand takes the nearest end. A line
// shows where between them something else has it now. The low end may be out of use: then the column is filled from its foot.
class ParamRange final : public juce::Component, private FrameClock::Listener
{
public:
	ParamRange(UiContext &context, const juce::String &lowId, const juce::String &highId, juce::Colour accent);
	~ParamRange() override;

	RangeEnd &getLow() { return low; }
	RangeEnd &getHigh() { return high; }
	void useLow(bool used);
	void setMover(std::function<std::optional<float>()> place) { mover = std::move(place); } // 0 to 1

	void paint(juce::Graphics &g) override;
	void resized() override;
	void enablementChanged() override { repaint(); }

private:
	void frame(double elapsedSeconds) override;
	RangeView state() const;
	juce::Rectangle<float> column() const;
	float heightOf(double value) const; // y

	UiContext &ui;
	const juce::Colour accent;
	RangeEnd low, high;
	std::function<std::optional<float>()> mover;
	RangeView drawn;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ParamRange)
};
