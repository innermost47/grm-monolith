// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/rolls/phrase/PhraseKeys.h"
#include "PluginProcessor.h"
#include "core/tuning/Tuning.h"
#include "models/window/ui.hpp"
#include "style/TuningTint.h"
#include "widgets/keys/tuning/TuningShifts.h"
#include "widgets/keys/PianoLayout.h"
#include "widgets/keys/Wheel.h"
#include <cmath>
#include <utility>

namespace
{
	constexpr float BLACK_LENGTH = 0.58f;						 // of a white key
	constexpr float NAMED_KEY = 11.5f, NAME = 9.0f, LARGEST_NAME = 12.0f; // px: a key high enough to be named, and the letters
	constexpr float SEAM = 1.0f;								 // px between two keys
	constexpr float SOFTEST = 0.35f;								 // a key pressed at its far end
	constexpr float CORNER = 3.0f, SINKS = 4.0f;					 // px: how far a key goes down
	constexpr double FLASH = 9.0, RELEASE = 11.0;					 // 1/s: how fast the light of a stroke fades, and the key comes back
	constexpr float STILL = 0.01f;
	constexpr double CLOSER = 1.2;							 // for a notch
}

PhraseKeys::PhraseKeys(UiContext &context, PhraseRoll &notes, PhraseSheet &shared) : ui(context), roll(notes), sheet(shared), hand(context)
{
	setName("Phrase keys");
	setTooltip("A click plays a key. Wheel, or two fingers: up and down. With Ctrl: more or fewer notes.");
}

juce::Rectangle<float> PhraseKeys::rowOf(int note) const
{
	return roll.getFrame().row(note).translated(0.0f, static_cast<float>(roll.getY() - getY())).withX(0.0f).withWidth(static_cast<float>(getWidth()));
}

juce::Rectangle<float> PhraseKeys::keyOf(int note) const
{
	const auto row = rowOf(note);
	if (PianoLayout::isBlack(note))
		return row.withWidth(row.getWidth() * BLACK_LENGTH);
	const auto rows = PianoLayout::whiteRows(note);
	return row.withTop(row.getBottom() - rows.getEnd() * row.getHeight()).withBottom(row.getBottom() - rows.getStart() * row.getHeight());
}

juce::String PhraseKeys::getTooltip()
{
	const auto at = getMouseXYRelative().toFloat();
	const int note = keyAt(at);
	const auto shift = roll.getFrame().folds() ? juce::String() : TuningShifts::said(TuningShifts::at(sheet.getVoice().tuned, note));
	return (shift.isEmpty() ? juce::String() : juce::String(instrument::Tuning::noteName(note)) + ", " + shift + " in its scale. ") + juce::SettableTooltipClient::getTooltip();
}

int PhraseKeys::keyAt(juce::Point<float> position) const
{
	const auto &frame = roll.getFrame();
	const int row = juce::jlimit(frame.lowest(), frame.highest(), frame.note(position.y - static_cast<float>(roll.getY() - getY())));
	if (PianoLayout::isBlack(row) && position.x < keyOf(row).getRight())
		return row;
	for (const int note : {row - 1, row, row + 1})
		if (note >= 0 && note <= 127 && !PianoLayout::isBlack(note) && position.y >= keyOf(note).getY() && position.y < keyOf(note).getBottom())
			return note;
	return row;
}

void PhraseKeys::advance(double elapsed)
{
	std::bitset<128> now, again; // again: the same key, struck once more
	const auto &phrase = sheet.drawn();
	if (const double at = sheet.playhead(); at >= 0.0 && phrase.enabled)
		phrase.eachSounding(at, [&](const instrument::PhraseNote &note)
		{
			if (phrase.audibleFrom(note, [&](int pitch) { return sheet.getVoice().group(pitch); }) > at)
				return true;
			const auto key = static_cast<std::size_t>(phrase.drawnRoll() ? juce::jlimit(0, 127, juce::roundToInt(roll.pitchOf(note, at))) : note.note);
			if (!now[key])
				again[key] = std::exchange(keys[key].since, note.start) != note.start;
			now.set(key);
			return phrase.together(); // a line plays its last note alone
		});
	const auto &frame = roll.getFrame();
	if (frame.folds()) // on the fingers
	{
		std::bitset<128> fingers;
		for (int n = 0; n < static_cast<int>(now.size()); ++n)
			if (now[static_cast<std::size_t>(n)] && frame.shown(n) < static_cast<int>(now.size()))
			{
				const auto shown = static_cast<std::size_t>(frame.shown(n));
				fingers.set(shown);
				again[shown] = again[shown] || again[static_cast<std::size_t>(n)];
			}
		now = fingers;
	}
	const auto light = [&](int key)
	{
		if (key >= 0 && key < static_cast<int>(now.size()) && frame.shown(key) < static_cast<int>(now.size()))
			now.set(static_cast<std::size_t>(frame.shown(key)));
	};
	for (int voice = 0; voice < instrument::VOICE_POOL_SIZE; ++voice)
		light(juce::roundToInt(ui.processor.roomNote(sheet.getTrack(), voice)));
	light(hand.note());
	const auto fade = [elapsed](float value, double rate)
	{
		const float left = value * static_cast<float>(std::exp(-rate * elapsed));
		return left < STILL ? 0.0f : left;
	};
	for (std::size_t n = 0; n < keys.size(); ++n)
	{
		auto &key = keys[n];
		const auto before = key;
		const bool struck = now[n] && (!held[n] || again[n]);
		key.struck = struck ? 1.0f : fade(key.struck, FLASH);
		key.down = now[n] ? 1.0f : fade(key.down, RELEASE);
		if (key.down != before.down || key.struck != before.struck)
			repaint(keyOf(static_cast<int>(n)).getSmallestIntegerContainer());
	}
	held = now;
}

void PhraseKeys::chooseNames()
{
	named.reset();
	const auto roomy = [this](int note) { return keyOf(note).getHeight() >= NAMED_KEY; };
	std::array<float, 128> middles;
	for (int n = 0; n < static_cast<int>(named.size()); ++n)
		middles[static_cast<std::size_t>(n)] = keyOf(n).getCentreY();
	const auto add = [&](int note)
	{
		for (int n = 0; n < static_cast<int>(named.size()); ++n)
			if (named[static_cast<std::size_t>(n)] && std::abs(middles[static_cast<std::size_t>(n)] - middles[static_cast<std::size_t>(note)]) < NAME)
				return;
		named.set(static_cast<std::size_t>(note));
	};
	for (int n = 0; n < static_cast<int>(named.size()); ++n)
		if (n % 12 == 0 || roomy(n))
			named.set(static_cast<std::size_t>(n));
	const auto &frame = roll.getFrame();
	for (const auto &note : sheet.drawn().notes)
		if (frame.shown(note.note) < static_cast<int>(named.size()))
			add(frame.shown(note.note));
}

void PhraseKeys::paint(juce::Graphics &g)
{
	chooseNames();
	const auto &frame = roll.getFrame();
	g.setColour(juce::Colour(ui::palette().obsidian));
	g.fillRect(getLocalBounds());
	g.reduceClipRegion(getLocalBounds().withTop(juce::roundToInt(frame.area.getY()) + roll.getY() - getY())); // the rows that pass under the ruler
	for (const bool black : {false, true})
		for (int n = juce::jmax(0, frame.lowest() - 1); n <= juce::jmin(127, frame.highest() + 1); ++n)
			if (PianoLayout::isBlack(n) == black)
				paintKey(g, n);
}

void PhraseKeys::paintKey(juce::Graphics &g, int note) const
{
	const auto &p = ui::palette();
	const juce::Colour ivory(p.warmWhite), dark(p.obsidian);
	const auto &state = keys[static_cast<std::size_t>(note)];
	const bool black = PianoLayout::isBlack(note);
	auto key = keyOf(note);
	key = key.withWidth(key.getWidth() - SINKS * state.down);
	const float corner = juce::jmin(CORNER, 0.3f * key.getHeight());
	const auto rounded = [&](juce::Rectangle<float> area)
	{
		juce::Path path;
		path.addRoundedRectangle(area.getX(), area.getY(), area.getWidth(), area.getHeight(), corner, corner, false, true, false, true);
		g.fillPath(path);
	};
	auto colour = black ? juce::Colour(p.charcoalLight) : ivory;
	if (const auto pointed = roll.pointedNote(); pointed && *pointed == note)
		colour = colour.interpolatedWith(sheet.ink(), 0.35f);
	colour = colour.interpolatedWith(sheet.ink().interpolatedWith(ivory, 0.55f * state.struck), state.down);
	if (black) // it stands clear of the white ones
	{
		g.setColour(dark);
		rounded(key);
		key = key.withTrimmedRight(SEAM).reduced(0.0f, SEAM);
	}
	else
		key = key.reduced(0.0f, 0.5f * SEAM);
	g.setColour(colour);
	rounded(key);
	if (!roll.getFrame().folds()) // on the fingers of a flute, a row is no note
		TuningTint::wash(g, key, corner, TuningShifts::at(sheet.getVoice().tuned, note));
	if (!named[static_cast<std::size_t>(note)])
		return;
	g.setFont(juce::FontOptions(juce::jlimit(NAME, LARGEST_NAME, key.getHeight() * 0.7f), juce::Font::bold));
	g.setColour(black ? ivory.interpolatedWith(dark, state.down) : dark);
	g.drawText(juce::String(instrument::Tuning::noteName(note)), key.withTrimmedRight(4.0f).expanded(0.0f, 3.0f), juce::Justification::centredRight, false);
}

void PhraseKeys::press(int note, float velocity)
{
	if (note == hand.note())
		return;
	hand.playOn(sheet.getTrack());
	if (note >= 0)
		hand.press(note, velocity);
	else
		hand.lift();
}

void PhraseKeys::mouseDown(const juce::MouseEvent &e)
{
	if (e.position.y >= roll.getFrame().area.getY() + static_cast<float>(roll.getY() - getY()))
		mouseDrag(e);
}

void PhraseKeys::mouseDrag(const juce::MouseEvent &e)
{
	press(keyAt(e.position), juce::jlimit(SOFTEST, 1.0f, SOFTEST + (1.0f - SOFTEST) * e.position.x / static_cast<float>(getWidth())));
}

void PhraseKeys::mouseUp(const juce::MouseEvent &) { press(-1, 0.0f); }

void PhraseKeys::mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &wheel)
{
	const auto there = e.getEventRelativeTo(&roll);
	e.mods.isCommandDown() ? roll.zoomPitch(Wheel::closer(wheel.deltaY, CLOSER), there.position.y) : roll.mouseWheelMove(there, wheel);
}
