// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "NoteGridPicker.h"
#include <algorithm>
#include "../core/CoreConstants.hpp"
#include "../core/Tuning.h"

namespace
{
	constexpr float CELL_GAP = 1.0f;
	constexpr float CELL_CORNER = 2.0f;
	constexpr float CELL_ASPECT = 0.6f;	  // cell height against its width
	constexpr float FONT_TO_CELL = 0.5f; // text height against the cell height
	constexpr int LOWEST_OCTAVE = instrument::SEQ_NOTE_MIN / instrument::OCTAVE_SEMITONES;
	constexpr int HIGHEST_OCTAVE = instrument::SEQ_NOTE_MAX / instrument::OCTAVE_SEMITONES;

	bool isSharp(int note)
	{
		return instrument::Tuning::pitchClassName(note).back() == '#';
	}
}

NoteGridPicker::NoteGridPicker(float width, int currentNote, juce::Colour accentColour, std::function<void(int)> onPick)
	: cellWidth(width), cellHeight(width * CELL_ASPECT), current(currentNote), accent(accentColour), pick(std::move(onPick))
{
	// the octave labels take one more column
	setSize(juce::roundToInt(2.0f * static_cast<float>(dimensions.notePickerPadding) + (instrument::OCTAVE_SEMITONES + 1) * cellWidth),
			juce::roundToInt(2.0f * static_cast<float>(dimensions.notePickerPadding) + static_cast<float>(octaveRows()) * cellHeight));
}

void NoteGridPicker::show(juce::Component &from, juce::Rectangle<int> target, float cellWidth, int currentNote, juce::Colour accentColour,
						  std::function<void(int)> onPick)
{
	// Inside the editor, not its top-level window: a host applies the display's scale to the editor alone (the VST3
	// wrapper's setScaleFactor is a transform on the editor), and the picker must share it.
	juce::Component *window = from.findParentComponentOfClass<juce::AudioProcessorEditor>();
	if (window == nullptr)
		window = from.getTopLevelComponent();
	juce::CallOutBox::launchAsynchronously(std::make_unique<NoteGridPicker>(cellWidth, currentNote, accentColour, std::move(onPick)),
										   window->getLocalArea(&from, target), window);
}

int NoteGridPicker::octaveRows()
{
	return HIGHEST_OCTAVE - LOWEST_OCTAVE + 1;
}

juce::Rectangle<float> NoteGridPicker::rowLabelBounds(int octaveRow) const
{
	const auto padding = static_cast<float>(dimensions.notePickerPadding);
	return juce::Rectangle<float>(padding, padding + static_cast<float>(octaveRow) * cellHeight, cellWidth, cellHeight);
}

juce::Rectangle<float> NoteGridPicker::cellBounds(int note) const
{
	const int row = HIGHEST_OCTAVE - note / instrument::OCTAVE_SEMITONES;
	const int column = note % instrument::OCTAVE_SEMITONES;
	const auto label = rowLabelBounds(row);
	return juce::Rectangle<float>(label.getRight() + static_cast<float>(column) * cellWidth, label.getY(), cellWidth, cellHeight)
		.reduced(CELL_GAP);
}

int NoteGridPicker::noteAt(juce::Point<float> position) const
{
	for (int note = instrument::SEQ_NOTE_MIN; note <= instrument::SEQ_NOTE_MAX; ++note)
	{
		if (cellBounds(note).contains(position))
			return note;
	}
	return -1;
}

void NoteGridPicker::paint(juce::Graphics &g)
{
	g.setFont(juce::FontOptions(std::max(typography.xxs, cellHeight * FONT_TO_CELL), juce::Font::bold));
	for (int row = 0; row < octaveRows(); ++row)
	{
		const int octaveStart = (HIGHEST_OCTAVE - row) * instrument::OCTAVE_SEMITONES;
		g.setColour(juce::Colour(palette.mediumGrey));
		g.drawText(juce::String(instrument::Tuning::noteName(octaveStart)), rowLabelBounds(row), juce::Justification::centredLeft);
	}

	for (int note = instrument::SEQ_NOTE_MIN; note <= instrument::SEQ_NOTE_MAX; ++note)
	{
		const auto cell = cellBounds(note);
		const bool selected = note == current, lit = note == hovered;
		juce::Colour fill(isSharp(note) ? palette.obsidian : palette.charcoalLight);
		if (selected)
			fill = accent;
		else if (lit)
			fill = accent.withAlpha(opacity.alpha04);
		g.setColour(fill);
		g.fillRoundedRectangle(cell, CELL_CORNER);

		g.setColour(selected ? juce::Colour(palette.obsidian) : juce::Colour(palette.warmWhite).withAlpha(isSharp(note) ? opacity.alpha06 : opacity.alpha09));
		g.drawText(juce::String(instrument::Tuning::pitchClassName(note)), cell, juce::Justification::centred);
	}
}

void NoteGridPicker::mouseMove(const juce::MouseEvent &e)
{
	const int note = noteAt(e.position);
	if (note == hovered)
		return;
	hovered = note;
	repaint();
}

void NoteGridPicker::mouseExit(const juce::MouseEvent &)
{
	hovered = -1;
	repaint();
}

void NoteGridPicker::mouseUp(const juce::MouseEvent &e)
{
	const int note = noteAt(e.position);
	if (note < 0)
		return;
	if (pick)
		pick(note);
	if (auto *box = findParentComponentOfClass<juce::CallOutBox>())
		box->dismiss();
}
