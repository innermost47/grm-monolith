// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/sequencer/steps/StepEditor.h"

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
	auto &content = *editor;
	const auto &box = juce::CallOutBox::launchAsynchronously(std::move(editor), window->getLocalArea(&from, target), window);
	const int border = 2 * box.getBorderSize();
	const float fit = std::min(static_cast<float>(window->getWidth()) / static_cast<float>(content.getWidth() + border),
							   static_cast<float>(window->getHeight()) / static_cast<float>(content.getHeight() + border));
	if (fit < 1.0f)
		content.setTransform(juce::AffineTransform::scale(fit));
}

void StepEditor::close(juce::Component &window)
{
	for (auto *child : window.getChildren())
		if (auto *box = dynamic_cast<juce::CallOutBox *>(child))
			for (auto *content : box->getChildren())
				if (auto *open = dynamic_cast<StepEditor *>(content))
				{
					open->notes.reset();
					open->curves.reset();
					open->hold.reset();
				}
}

void StepEditor::resized()
{
	if (notes == nullptr)
		return;
	auto area = getLocalBounds();
	notes->setBounds(area.removeFromTop(notes->getHeight()).withSizeKeepingCentre(notes->getWidth(), notes->getHeight()));
	if (curves != nullptr)
		curves->setBounds(area.reduced(dimensions.notePickerPadding, 0).withTrimmedBottom(dimensions.notePickerPadding));
}
