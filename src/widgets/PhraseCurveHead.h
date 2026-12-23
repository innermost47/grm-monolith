// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <functional>
#include "../models/ControlView.hpp"
#include "IconButton.h"

// What stands before a curve: a cross that deletes it, its knob, and a caret that folds it; under them when it is open, ready
// shapes and its lock. Folded, one line.
class PhraseCurveHead final : public juce::Component
{
public:
	PhraseCurveHead();

	void show(const instrument::ControlView &view, juce::Colour ink, bool front, bool folded, bool locked);
	std::function<void()> onShapes, onRemove, onFold;
	std::function<void(bool on)> onLock;

	void paint(juce::Graphics &g) override;
	void resized() override;
	void mouseUp(const juce::MouseEvent &e) override;

private:
	instrument::ControlView control;
	juce::Colour colour;
	bool front = false, folded = false;
	juce::Rectangle<int> title;
	IconButton cross, close, unfold, lock;
	juce::TextButton shapes{"Shapes"};
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PhraseCurveHead)
};
