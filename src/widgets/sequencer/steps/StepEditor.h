// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <memory>
#include "widgets/rolls/NoteGridPicker.h"
#include "core/sequencer/PatternHold.h"
#include "widgets/sequencer/steps/StepCurveLanes.h"

// The window of a sequencer step: its note or its stroke above, the curves of its track below, unless they are already in sight.
class StepEditor : public juce::Component
{
public:
	StepEditor(std::unique_ptr<juce::Component> picker, // of its note, as large as it wants
			   std::unique_ptr<StepCurveLanes> curveLanes, std::unique_ptr<instrument::PatternHold> held); // its pattern stays in sight

	// Shows it in a call-out pointing at `target` (in `from`'s coordinates), inside the plugin's editor: it takes the
	// scale the host gives the editor. It shrinks to fit a small one.
	static void show(juce::Component &from, juce::Rectangle<int> target, std::unique_ptr<StepEditor> editor);
	// The call-out outlives the editor it is in by one message: what it holds goes with the editor.
	static void close(juce::Component &window);

	void resized() override;

private:
	std::unique_ptr<juce::Component> notes;
	std::unique_ptr<StepCurveLanes> curves;
	std::unique_ptr<instrument::PatternHold> hold;
	ui::Dimensions dimensions;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StepEditor)
};
