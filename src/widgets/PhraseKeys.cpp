// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PhraseKeys.h"
#include "../core/Tuning.h"
#include "../models/ui.hpp"
#include "Wheel.h"

namespace
{
	constexpr float BLACK_LENGTH = 0.62f, NAMED_ROW = 10.5f, NAME = 9.0f; // of a white key; px from which every row is named, and that a name takes
	constexpr float SOFTEST = 0.35f;						 // a key pressed at its far end
	constexpr double CLOSER = 1.2;							 // for a notch
	bool isBlack(int note) { return juce::MidiMessage::isMidiNoteBlack(note); }
}

PhraseKeys::PhraseKeys(PhraseRoll &notes, PhraseSheet &shared) : roll(notes), sheet(shared)
{
	setName("Phrase keys");
	setTooltip("Click to hear a key. Wheel, or two fingers: up and down. With Ctrl: more or fewer notes.");
}

juce::Rectangle<float> PhraseKeys::rowOf(int note) const
{
	return roll.getFrame().row(note).translated(0.0f, static_cast<float>(roll.getY() - getY())).withX(0.0f).withWidth(static_cast<float>(getWidth()));
}

void PhraseKeys::refresh()
{
	const double at = sheet.playhead();
	const auto *note = at >= 0.0 && sheet.drawn().enabled ? sheet.drawn().noteAt(at) : nullptr;
	const int now = note != nullptr ? note->note : -1;
	if (const int last = std::exchange(sounding, now); last != now)
		for (const int one : {last, now})
			if (one >= 0)
				repaint(rowOf(one).getSmallestIntegerContainer());
}

void PhraseKeys::chooseNames()
{
	named.reset();
	const auto &frame = roll.getFrame();
	if (frame.rowHeight() >= NAMED_ROW)
	{
		named.set();
		return;
	}
	for (int n = 0; n < static_cast<int>(named.size()); n += 12)
		named.set(static_cast<std::size_t>(n));
	const int room = static_cast<int>(std::ceil(NAME / frame.rowHeight()));
	const auto add = [this, room](int note)
	{
		for (int n = juce::jmax(0, note - room + 1); n < juce::jmin(static_cast<int>(named.size()), note + room); ++n)
			if (named[static_cast<std::size_t>(n)])
				return;
		named.set(static_cast<std::size_t>(note));
	};
	for (const auto &note : sheet.drawn().notes)
		add(note.note);
}

void PhraseKeys::paint(juce::Graphics &g)
{
	chooseNames();
	const auto &p = ui::palette();
	const auto &frame = roll.getFrame();
	g.setColour(juce::Colour(p.obsidian));
	g.fillRect(getLocalBounds());
	const juce::Colour ivory(p.warmWhite), ebony(p.charcoalDark);
	const auto pointed = roll.pointedNote();
	const bool everyName = frame.rowHeight() >= NAMED_ROW;
	g.setFont(juce::FontOptions(everyName ? juce::jlimit(NAME, 12.0f, frame.rowHeight() * 0.85f) : NAME, juce::Font::bold));
	g.reduceClipRegion(getLocalBounds().withTop(juce::roundToInt(frame.area.getY()) + roll.getY() - getY())); // the rows that pass under the ruler
	for (int n = frame.lowest(); n <= frame.highest(); ++n)
	{
		const auto row = rowOf(n);
		const bool black = isBlack(n), lit = n == sounding || n == pressed;
		auto colour = black ? ebony : ivory;
		if (lit)
			colour = sheet.ink();
		else if (pointed && *pointed == n)
			colour = colour.interpolatedWith(sheet.ink(), 0.35f);
		if (black)
		{
			// Between two white keys, that meet behind it.
			g.setColour(ivory);
			g.fillRect(row);
			g.setColour(juce::Colour(p.obsidian).withAlpha(0.35f));
			g.fillRect(row.withSizeKeepingCentre(row.getWidth(), 1.0f));
			g.setColour(colour);
			g.fillRoundedRectangle(row.withWidth(row.getWidth() * BLACK_LENGTH).withTrimmedLeft(-4.0f), 2.5f);
		}
		else
		{
			g.setColour(colour);
			g.fillRect(row);
			if (n % 12 == 0 || n % 12 == 5) // C and F: no black key under them
			{
				g.setColour(juce::Colour(p.obsidian).withAlpha(0.35f));
				g.fillRect(row.withTop(row.getBottom() - 1.0f));
			}
		}
		if (n >= 0 && n < static_cast<int>(named.size()) && named[static_cast<std::size_t>(n)])
		{
			g.setColour(juce::Colour(black && !lit ? p.mediumGrey : p.obsidian));
			const auto place = black ? row.withWidth(row.getWidth() * BLACK_LENGTH) : row;
			g.drawText(juce::String(instrument::Tuning::noteName(n)), place.withTrimmedRight(6.0f).expanded(0.0f, 3.0f), juce::Justification::centredRight, false);
		}
	}
}

void PhraseKeys::press(int note, float velocity)
{
	if (note == pressed)
		return;
	if (onPlay)
	{
		if (pressed >= 0)
			onPlay(pressed, 0.0f);
		if (note >= 0)
			onPlay(note, velocity);
	}
	pressed = note;
	repaint();
}

void PhraseKeys::mouseDown(const juce::MouseEvent &e) { mouseDrag(e); }

void PhraseKeys::mouseDrag(const juce::MouseEvent &e)
{
	const auto &frame = roll.getFrame();
	const float y = e.position.y - static_cast<float>(roll.getY() - getY());
	const int note = juce::jlimit(frame.lowest(), frame.highest(), frame.note(y));
	press(note, juce::jlimit(SOFTEST, 1.0f, SOFTEST + (1.0f - SOFTEST) * e.position.x / static_cast<float>(getWidth())));
}

void PhraseKeys::mouseUp(const juce::MouseEvent &) { press(-1, 0.0f); }

void PhraseKeys::mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &wheel)
{
	const auto there = e.getEventRelativeTo(&roll);
	e.mods.isCommandDown() ? roll.zoomPitch(Wheel::closer(wheel.deltaY, CLOSER), there.position.y) : roll.mouseWheelMove(there, wheel);
}
