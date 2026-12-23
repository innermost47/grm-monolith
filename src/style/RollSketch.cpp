// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "RollSketch.h"
#include "../models/PhraseFrame.hpp"
#include "../models/ui.hpp"
#include "BrushStroke.h"

namespace
{
	constexpr int LOW = 60, KEYS = 12; // an octave
	constexpr float KEYBOARD = 0.17f, NOTES = 0.74f, BLACK_LENGTH = 0.6f; // shares of the picture, and of a key
	constexpr float CORNER = 8.0f;
	struct Line { float from, to; int note; };
	constexpr Line MELODY[] = {{0.02f, 0.22f, 62}, {0.24f, 0.36f, 65}, {0.37f, 0.62f, 69}, {0.64f, 0.74f, 67}, {0.75f, 0.98f, 64}};
}

void RollSketch::draw(juce::Graphics &g, juce::Rectangle<float> area, instrument::RollKind kind, juce::Colour ink)
{
	juce::Graphics::ScopedSaveState saved(g);
	juce::Path rounded;
	rounded.addRoundedRectangle(area, CORNER);
	g.reduceClipRegion(rounded);
	g.setColour(juce::Colour(ui::palette().obsidian));
	g.fillRect(area);
	switch (kind)
	{
	case instrument::RollKind::Piano:
	default: piano(g, area, ink); break;
	}
}

void RollSketch::piano(juce::Graphics &g, juce::Rectangle<float> area, juce::Colour ink)
{
	const auto &p = ui::palette();
	auto notes = area.removeFromTop(area.getHeight() * NOTES);
	const auto keys = notes.removeFromLeft(area.getWidth() * KEYBOARD);
	const float row = notes.getHeight() / KEYS;
	const auto rowOf = [&](int note) { return notes.getBottom() - static_cast<float>(note - LOW + 1) * row; };
	g.setColour(juce::Colour(p.warmWhite));
	g.fillRect(keys);
	for (int note = LOW; note < LOW + KEYS; ++note)
	{
		const bool black = juce::MidiMessage::isMidiNoteBlack(note);
		g.setColour(juce::Colour(black ? p.obsidian : p.charcoalDark));
		g.fillRect(notes.withY(rowOf(note)).withHeight(row));
		if (black)
			g.fillRect(keys.withY(rowOf(note)).withHeight(row).withWidth(keys.getWidth() * BLACK_LENGTH));
	}
	g.setColour(juce::Colour(p.steelGrey).withAlpha(0.25f));
	for (int beat = 1; beat < 4; ++beat)
		g.fillRect(notes.getX() + notes.getWidth() * 0.25f * static_cast<float>(beat), area.getY() - notes.getHeight(), 1.0f, notes.getHeight() + area.getHeight());
	g.setColour(ink);
	for (const auto &line : MELODY)
	{
		const float y = rowOf(line.note) + 0.5f * row;
		g.fillPath(BrushStroke::line({notes.getX() + line.from * notes.getWidth(), y}, {notes.getX() + line.to * notes.getWidth(), y}, row));
	}
	const auto under = area.withLeft(notes.getX()).reduced(0.0f, area.getHeight() * 0.18f);
	juce::Path curve;
	curve.startNewSubPath(under.getX(), under.getBottom());
	curve.cubicTo(under.getX() + under.getWidth() * 0.3f, under.getY() - under.getHeight() * 0.4f, under.getX() + under.getWidth() * 0.6f, under.getBottom() + under.getHeight() * 0.4f, under.getRight(), under.getY());
	g.fillPath(BrushStroke::along(curve, 2.4f));
}
