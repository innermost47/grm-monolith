// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <functional>
#include "models/modules/ControlView.hpp"
#include "widgets/shell/IconButton.h"
#include "widgets/gestures/CurveShapes.h"

// What stands before a curve: a cross that deletes it, its knob, and a caret that folds it; under them when it is open, ready
// shapes and its lock. Folded, one line.
class PhraseCurveHead final : public juce::Component
{
public:
	PhraseCurveHead(PhraseSheet &sheet, const TrackKnobs &knobs, PhraseCurve &curve);

	void show(const instrument::ControlView &view, juce::Colour ink, bool front, bool folded, bool locked);
	std::function<void()> onRemove, onFold;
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
	CurveShapes shapes;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PhraseCurveHead)
};
