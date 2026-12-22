// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <functional>
#include <string>
#include <vector>
#include "../models/IconChoice.hpp"
#include "../models/ui.hpp"

// A choice parameter as a row of SVG icons, one per choice: a click selects, the selected icon is lit in the
// accent colour, every icon names its choice in a tooltip. Right clicks are left to the parent (MIDI learn).
class IconChoiceSelector : public juce::Component, public juce::SettableTooltipClient
{
public:
	IconChoiceSelector(juce::AudioProcessorValueTreeState &apvts, const juce::String &paramId, juce::Colour accentColour);

	int getSelectedIndex() const { return selected; }
	int getNumChoices() const { return static_cast<int>(choices.size()); }
	const std::vector<ui::IconChoice> &getChoices() const { return choices; }
	juce::String getSelectedName() const;
	// A label naming the parameter and its selected choice, joined by a middle dot ("Body - Membrane").
	juce::String caption(const juce::String &parameterName) const;

	// Renames, redraws or dims the choices when what they stand for changes (an LFO target follows its knob).
	void setRange(int first, int end)
	{
		firstChoice = first;
		endChoice = end;
		setHovered(-1);
		repaint();
	}
	void setRows(int count) { rows = juce::jmax(1, count); repaint(); }
	void setChoices(std::vector<ui::IconChoice> updated);

	// Called on the message thread whenever the selection changes (by a click, the host or a preset).
	std::function<void()> onChange, onSelection;
	// Called when the user clicks a choice, the selected one included.
	std::function<void()> onPick;

	void paint(juce::Graphics &g) override;
	void mouseMove(const juce::MouseEvent &e) override;
	void mouseExit(const juce::MouseEvent &e) override;
	void mouseDown(const juce::MouseEvent &e) override;
	void enablementChanged() override { repaint(); }

private:
	int cellAt(juce::Point<float> position) const;
	juce::Rectangle<float> cellBounds(int index) const;
	void setHovered(int index);
	void showSelection(float value);

	std::vector<ui::IconChoice> choices;
	juce::Colour accent;
	ui::Palette palette;
	int selected = 0;
	int hovered = -1;
	int rows = 1;
	int firstChoice = 0, endChoice = 0;
	std::unique_ptr<juce::ParameterAttachment> attachment;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(IconChoiceSelector)
};
