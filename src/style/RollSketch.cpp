// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "style/RollSketch.h"
#include "models/rolls/PhraseFrame.hpp"
#include "models/window/ui.hpp"
#include "style/BrushStroke.h"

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
	case instrument::RollKind::Steps: steps(g, area, ink); break;
	case instrument::RollKind::Paint:
		piano(g, area, juce::Colour(ui::palette().cyan));
		g.setColour(juce::Colour(ui::palette().amber));
		for (int i = 0; i < 6; ++i)
			g.fillRoundedRectangle(area.getX() + area.getWidth() * (0.25f + 0.11f * static_cast<float>(i)), area.getBottom() - 13.0f, area.getWidth() * 0.06f, 5.0f, 2.0f);
		break;
	case instrument::RollKind::Drone: drone(g, area, ink); break;
	case instrument::RollKind::Strings: strings(g, area, ink); break;
	default: piano(g, area, ink); break;
	}
}

// A stroke stands where the body is struck, as wide as it is strong.
void RollSketch::steps(juce::Graphics &g, juce::Rectangle<float> area, juce::Colour ink)
{
	constexpr int COLUMNS = 8;
	constexpr float STROKES[COLUMNS] = {0.34f, 0.0f, 0.2f, 0.26f, 0.0f, 0.34f, 0.18f, 0.24f}, HEIGHTS[COLUMNS] = {0.3f, 0.5f, 0.55f, 0.4f, 0.5f, 0.32f, 0.62f, 0.45f};
	area.reduce(8.0f, 10.0f);
	const float width = area.getWidth() / COLUMNS;
	for (int i = 0; i < COLUMNS; ++i)
	{
		const auto box = area.withX(area.getX() + static_cast<float>(i) * width).withWidth(width).reduced(2.0f, 0.0f);
		g.setColour(juce::Colour(i / 4 % 2 == 0 ? ui::palette().charcoalLight : ui::palette().charcoal));
		g.fillRoundedRectangle(box, 5.0f);
		const float r = juce::jmax(1.5f, STROKES[i] * width);
		g.setColour(STROKES[i] > 0.0f ? ink : juce::Colour(ui::palette().coolGrey));
		g.fillPath(BrushStroke::drop({box.getCentreX(), box.getY() + HEIGHTS[i] * box.getHeight()}, r, i));
	}
}

// One line that goes on, louder and softer, and what happens on it.
void RollSketch::drone(juce::Graphics &g, juce::Rectangle<float> area, juce::Colour ink)
{
	constexpr float HEIGHTS[] = {0.62f, 0.62f, 0.6f, 0.36f, 0.34f, 0.4f, 0.62f, 0.64f, 0.62f}, WIDTHS[] = {7.0f, 11.0f, 9.0f, 12.0f, 14.0f, 9.0f, 7.0f, 12.0f, 8.0f};
	g.setColour(juce::Colour(ui::palette().steelGrey).withAlpha(0.22f));
	for (int k = 1; k < 7; ++k)
		g.fillRect(area.getX(), area.getY() + area.getHeight() * static_cast<float>(k) / 7.0f, area.getWidth(), 1.0f);
	std::vector<juce::Point<float>> centres;
	std::vector<float> widths;
	juce::Path way;
	const auto at = [&](std::size_t i) { return juce::Point<float>(area.getX() + area.getWidth() * static_cast<float>(i) / 8.0f, area.getY() + HEIGHTS[i] * area.getHeight()); };
	way.startNewSubPath(at(0));
	for (std::size_t i = 1; i < std::size(HEIGHTS); ++i)
	{
		const auto a = at(i - 1), b = at(i);
		way.cubicTo(0.5f * (a.x + b.x), a.y, 0.5f * (a.x + b.x), b.y, b.x, b.y);
	}
	constexpr int MOMENTS = 64;
	for (int k = 0; k <= MOMENTS; ++k)
	{
		const float share = static_cast<float>(k) / MOMENTS, place = share * 8.0f;
		const auto i = juce::jmin(static_cast<std::size_t>(place), std::size_t{7});
		centres.push_back(way.getPointAlongPath(share * way.getLength()));
		widths.push_back(WIDTHS[i] + (place - static_cast<float>(i)) * (WIDTHS[i + 1] - WIDTHS[i]));
	}
	g.setColour(ink);
	g.fillPath(BrushStroke::ribbon(centres, widths));
	g.setColour(juce::Colour(ui::palette().warmWhite));
	for (const float x : {0.22f, 0.5f, 0.84f})
		g.fillRoundedRectangle(area.getX() + x * area.getWidth(), area.getY() + 8.0f, 16.0f, 4.0f, 2.0f);
}

void RollSketch::strings(juce::Graphics &g, juce::Rectangle<float> area, juce::Colour ink)
{
	constexpr float MOMENTS[] = {0.1f, 0.34f, 0.55f, 0.74f}, SIZES[] = {7.0f, 6.0f, 6.0f, 9.0f};
	constexpr int ROWS[] = {2, 1, 0, 3};
	for (int k = 0; k < 4; ++k)
	{
		const float y = area.getY() + area.getHeight() * (static_cast<float>(ROWS[k]) + 0.5f) / 4.0f, x = area.getX() + MOMENTS[k] * area.getWidth();
		g.setColour(ink.withAlpha(0.35f));
		g.fillRect(area.getX(), y - 0.6f, area.getWidth(), 1.2f);
		juce::Path rings; // it dies away
		rings.addTriangle(x, y - 0.7f * SIZES[k], x, y + 0.7f * SIZES[k], juce::jmin(area.getRight(), x + 0.6f * area.getWidth()), y);
		g.setGradientFill(juce::ColourGradient::horizontal(ink.withAlpha(0.6f), x, ink.withAlpha(0.0f), x + 0.6f * area.getWidth()));
		g.fillPath(rings);
		g.setColour(ink);
		g.fillEllipse(juce::Rectangle<float>(2.0f * SIZES[k], 2.0f * SIZES[k]).withCentre({x, y}));
	}
	g.setColour(juce::Colour(ui::palette().gold));
	g.fillRect(area.getX() + 0.93f * area.getWidth(), area.getY(), 2.0f, area.getHeight());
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
