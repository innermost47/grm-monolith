// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <functional>
#include "../models/ui.hpp"

// Picks a sequencer note on a compact grid, one row per octave (highest on top), one cell per note: it fits a
// host's small plugin window where a long menu would be cut. Its cells are as wide as the steps it edits, so it
// grows and shrinks with the plugin's window (a host may show it small). The current note is lit in the accent colour.
class NoteGridPicker : public juce::Component
{
public:
	NoteGridPicker(float cellWidth, int currentNote, juce::Colour accentColour, std::function<void(int)> onPick);

	// Shows a picker in a call-out pointing at `target` (in `from`'s coordinates), inside the plugin's editor: it
	// takes the scale the host gives the editor.
	static void show(juce::Component &from, juce::Rectangle<int> target, float cellWidth, int currentNote, juce::Colour accentColour,
					 std::function<void(int)> onPick);

	void paint(juce::Graphics &g) override;
	void mouseMove(const juce::MouseEvent &e) override;
	void mouseExit(const juce::MouseEvent &e) override;
	void mouseUp(const juce::MouseEvent &e) override;

private:
	int noteAt(juce::Point<float> position) const;
	juce::Rectangle<float> cellBounds(int note) const;
	juce::Rectangle<float> rowLabelBounds(int octaveRow) const;
	static int octaveRows();

	const float cellWidth, cellHeight;
	const int current;
	const juce::Colour accent;
	std::function<void(int)> pick;
	int hovered = -1;
	ui::Palette palette;
	ui::Dimensions dimensions;
	ui::Typography typography;
	ui::Opacity opacity;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NoteGridPicker)
};
