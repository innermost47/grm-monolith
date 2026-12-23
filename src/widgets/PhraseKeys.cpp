// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PhraseKeys.h"
#include "../PluginProcessor.h"
#include "../core/Tuning.h"
#include "../models/ui.hpp"
#include "PianoLayout.h"
#include "Wheel.h"
#include <cmath>

namespace
{
	constexpr float BLACK_LENGTH = 0.62f, NAMED_ROW = 10.5f, NAME = 9.0f; // of a white key; px from which every row is named, and that a name takes
	constexpr float SOFTEST = 0.35f;								 // a key pressed at its far end
	constexpr float CORNER = 3.0f, SINKS = 4.0f;					 // px: how far a key goes down
	constexpr double FLASH = 9.0, RELEASE = 11.0;					 // 1/s: how fast the light of a stroke fades, and the key comes back
	constexpr float STILL = 0.01f;
	constexpr float EBONY = 0.16f; // of ivory in a black key, so that it shows on the dark ground
	constexpr double CLOSER = 1.2;							 // for a notch
}

PhraseKeys::PhraseKeys(UiContext &context, PhraseRoll &notes, PhraseSheet &shared) : ui(context), roll(notes), sheet(shared)
{
	setName("Phrase keys");
	setTooltip("Click to hear a key. Wheel, or two fingers: up and down. With Ctrl: more or fewer notes.");
}

juce::Rectangle<float> PhraseKeys::rowOf(int note) const
{
	return roll.getFrame().row(note).translated(0.0f, static_cast<float>(roll.getY() - getY())).withX(0.0f).withWidth(static_cast<float>(getWidth()));
}

void PhraseKeys::advance(double elapsed)
{
	std::bitset<128> now;
	const double at = sheet.playhead();
	const auto *note = at >= 0.0 && sheet.drawn().enabled ? sheet.drawn().noteAt(at) : nullptr;
	if (note != nullptr)
		now.set(static_cast<std::size_t>(note->note));
	const bool again = note != nullptr && note->start != lastStart; // the same key, struck once more
	lastStart = note != nullptr ? note->start : -1.0;
	for (int voice = 0; voice < instrument::VOICE_POOL_SIZE; ++voice)
		if (const int key = juce::roundToInt(ui.processor.roomNote(sheet.getTrack(), voice)); key >= 0 && key < static_cast<int>(now.size()))
			now.set(static_cast<std::size_t>(key));
	if (pressed >= 0)
		now.set(static_cast<std::size_t>(pressed));
	const auto fade = [elapsed](float value, double rate)
	{
		const float left = value * static_cast<float>(std::exp(-rate * elapsed));
		return left < STILL ? 0.0f : left;
	};
	for (std::size_t n = 0; n < keys.size(); ++n)
	{
		auto &key = keys[n];
		const auto before = key;
		const bool struck = now[n] && (!held[n] || (again && static_cast<int>(n) == note->note));
		key.struck = struck ? 1.0f : fade(key.struck, FLASH);
		key.down = now[n] ? 1.0f : fade(key.down, RELEASE);
		if (key.down != before.down || key.struck != before.struck)
			repaint(rowOf(static_cast<int>(n)).getSmallestIntegerContainer());
	}
	held = now;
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
	const juce::Colour ivory(p.warmWhite), dark(p.obsidian), ebony = juce::Colour(p.charcoalLight).interpolatedWith(ivory, EBONY);
	const auto pointed = roll.pointedNote();
	const bool everyName = frame.rowHeight() >= NAMED_ROW;
	g.setFont(juce::FontOptions(everyName ? juce::jlimit(NAME, 12.0f, frame.rowHeight() * 0.85f) : NAME, juce::Font::bold));
	g.reduceClipRegion(getLocalBounds().withTop(juce::roundToInt(frame.area.getY()) + roll.getY() - getY())); // the rows that pass under the ruler
	for (int n = juce::jmax(0, frame.lowest()); n <= juce::jmin(127, frame.highest()); ++n)
	{
		// A white key takes the whole width, a black one is short and leaves the ground bare before it.
		const auto &state = keys[static_cast<std::size_t>(n)];
		const auto row = rowOf(n);
		const bool black = PianoLayout::isBlack(n);
		const float length = row.getWidth() * (black ? BLACK_LENGTH : 1.0f) - SINKS * state.down;
		const auto key = row.withWidth(length).withTrimmedLeft(-CORNER).withTrimmedBottom(juce::jmin(1.0f, row.getHeight() * 0.12f));
		auto colour = black ? ebony : ivory;
		if (pointed && *pointed == n)
			colour = colour.interpolatedWith(sheet.ink(), 0.35f);
		colour = colour.interpolatedWith(sheet.ink().interpolatedWith(ivory, 0.55f * state.struck), state.down);
		g.setColour(colour);
		g.fillRoundedRectangle(key, juce::jmin(CORNER, 0.3f * row.getHeight()));
		if (named[static_cast<std::size_t>(n)])
		{
			g.setColour(black ? ivory.interpolatedWith(dark, state.down) : dark);
			g.drawText(juce::String(instrument::Tuning::noteName(n)), key.withTrimmedRight(5.0f).expanded(0.0f, 3.0f), juce::Justification::centredRight, false);
		}
	}
}

void PhraseKeys::press(int note, float velocity)
{
	if (note == pressed)
		return;
	auto &hand = ui.processor.screenKeys();
	if (pressed >= 0)
		hand.play(pressed, 0.0f, sheet.getTrack());
	if (note >= 0)
		hand.play(note, velocity, sheet.getTrack());
	pressed = note;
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
