// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "StepEditor.h"

StepEditor::StepEditor(std::unique_ptr<juce::Component> picker, std::unique_ptr<StepCurveLanes> curveLanes, std::unique_ptr<instrument::PatternHold> held)
	: notes(std::move(picker)), curves(std::move(curveLanes)), hold(std::move(held))
{
	addAndMakeVisible(*notes);
	if (curves != nullptr)
		addAndMakeVisible(*curves);
	const int width = std::max(notes->getWidth(), dimensions.stepEditorMinWidth);
	setSize(width, notes->getHeight() + (curves != nullptr ? StepCurveLanes::LANES * juce::roundToInt(static_cast<float>(width) * dimensions.stepLaneAspect) : 0));
}

void StepEditor::show(juce::Component &from, juce::Rectangle<int> target, std::unique_ptr<StepEditor> editor)
{
	// Inside the editor, not its top-level window: a host applies the display's scale to the editor alone (the VST3
	// wrapper's setScaleFactor is a transform on the editor), and this window must share it.
	juce::Component *window = from.findParentComponentOfClass<juce::AudioProcessorEditor>();
	if (window == nullptr)
		window = from.getTopLevelComponent();
	juce::CallOutBox::launchAsynchronously(std::move(editor), window->getLocalArea(&from, target), window);
}

void StepEditor::resized()
{
	auto area = getLocalBounds();
	notes->setBounds(area.removeFromTop(notes->getHeight()).withSizeKeepingCentre(notes->getWidth(), notes->getHeight()));
	if (curves != nullptr)
		curves->setBounds(area.reduced(dimensions.notePickerPadding, 0).withTrimmedBottom(dimensions.notePickerPadding));
}
