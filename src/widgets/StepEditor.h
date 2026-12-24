// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <memory>
#include "NoteGridPicker.h"
#include "../core/PatternHold.h"
#include "StepCurveLanes.h"

// The window of a sequencer step: its note or its stroke above, the curves of its track below, unless they are already in sight.
class StepEditor : public juce::Component
{
public:
	StepEditor(std::unique_ptr<juce::Component> picker, // of its note, as large as it wants
			   std::unique_ptr<StepCurveLanes> curveLanes, std::unique_ptr<instrument::PatternHold> held); // its pattern stays in sight

	// Shows it in a call-out pointing at `target` (in `from`'s coordinates), inside the plugin's editor: it takes the
	// scale the host gives the editor.
	static void show(juce::Component &from, juce::Rectangle<int> target, std::unique_ptr<StepEditor> editor);

	void resized() override;

private:
	const std::unique_ptr<juce::Component> notes;
	const std::unique_ptr<StepCurveLanes> curves;
	const std::unique_ptr<instrument::PatternHold> hold;
	ui::Dimensions dimensions;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StepEditor)
};
