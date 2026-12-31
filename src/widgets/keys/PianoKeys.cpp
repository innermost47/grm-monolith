// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/keys/PianoKeys.h"
#include "PluginProcessor.h"
#include "core/drones/DroneConstants.hpp"
#include "core/midi/KeyRangeConstants.hpp"
#include "core/modules/ModulePower.hpp"
#include "core/modules/ParameterRegistry.h"
#include "core/tuning/Tuning.h"
#include "models/window/ui.hpp"

namespace
{
	constexpr float CORNER = 3.0f, SILENT = 0.45f; // of the brightness of a key that plays nothing
	constexpr float TAB = 5.0f, TAB_LOW = 6.0f, TAB_ASIDE = 0.2f, NAME_ROOM = 14.0f, LETTER = 13.0f; // px, and of the width: the tab of a drone
	constexpr const char *KEYBOARD_ID = "keyboard", *BODY_ID = "geom";
}

PianoKeys::PianoKeys(UiContext &context) : ui(context), hand(context), heard(context.state), drones(context), mouths(context)
{
	setName("Keys");
	lit.fill(-1);
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
		for (const auto *id : {instrument::keyrange::LOW_ID, instrument::keyrange::HIGH_ID, instrument::power::ID, KEYBOARD_ID, BODY_ID})
			heard.add(juce::String(instrument::ParameterRegistry::modulePrefix(m)) + id);
	ui.frames.add(this);
}

PianoKeys::~PianoKeys()
{
	press(-1, 0.0f);
	ui.frames.remove(this);
}

void PianoKeys::listen()
{
	answered.fill(false);
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
	{
		const juce::String prefix(instrument::ParameterRegistry::modulePrefix(m));
		const auto read = [&](const char *id) { return ui.state.getRawParameterValue(prefix + id)->load(); };
		if (read(KEYBOARD_ID) < 0.5f || instrument::power::soundingBody(read(instrument::power::ID), juce::roundToInt(read(BODY_ID))) == instrument::GEOM_OFF)
			continue;
		if (read(instrument::drones::ON_ID) >= 0.5f) // its keys are marked on their own
			continue;
		const auto [low, high] = std::minmax(juce::roundToInt(read(instrument::keyrange::LOW_ID)), juce::roundToInt(read(instrument::keyrange::HIGH_ID)));
		std::fill(answered.begin() + low, answered.begin() + high + 1, true);
	}
	for (int key = 0; key < static_cast<int>(answered.size()); ++key)
		answered[static_cast<std::size_t>(key)] |= drones.moduleOfKey(key) != DroneMarks::NOBODY;
}

void PianoKeys::frame(double)
{
	if (!isShowing())
		return;
	const bool starts = drones.moved();
	bool changed = heard.moved() || starts;
	if (changed)
		listen();
	changed |= mouths.moved();
	changed |= lettersMoved();
	std::array<int, 128> now;
	now.fill(-1);
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
		for (int voice = 0; voice < instrument::RENDER_VOICES; ++voice)
			if (const int key = juce::roundToInt(ui.processor.roomNote(m, voice)); key >= 0 && key < static_cast<int>(now.size()) && !mouths.takes(m, key))
				now[static_cast<std::size_t>(key)] = m;
	changed |= std::exchange(lit, now) != now;
	if (changed)
		repaint();
}

bool PianoKeys::lettersMoved()
{
	const auto *alone = ui.processor.standalone();
	if (alone == nullptr)
		return false;
	const bool free = ui.letters.taken() == nullptr;
	const bool other = std::exchange(letters, alone->computer.version()) != alone->computer.version();
	return (std::exchange(lettersFree, free) != free) || other;
}

// The letter of the computer that plays it, faint while a view keeps the letters for itself.
void PianoKeys::paintLetter(juce::Graphics &g, int note, juce::Rectangle<float> key) const
{
	const auto *alone = ui.processor.standalone();
	const auto letter = alone != nullptr ? alone->computer.letterOf(note) : 0;
	if (letter == 0)
		return;
	const bool black = PianoLayout::isBlack(note);
	const auto &p = ui::palette();
	g.setColour((black ? juce::Colour(p.gold) : juce::Colour(p.obsidian)).withAlpha(lettersFree ? 1.0f : 0.3f));
	g.setFont(juce::FontOptions(LETTER, juce::Font::bold));
	const float low = black ? 3.0f : note % instrument::OCTAVE_SEMITONES == 0 ? NAME_ROOM + 5.0f : 5.0f;
	g.drawText(juce::String::charToString(letter).toUpperCase(), key.withTrimmedBottom(low).removeFromBottom(LETTER + 1.0f), juce::Justification::centred, false);
}

int PianoKeys::keyAt(juce::Point<float> position) const
{
	for (const bool black : {true, false})
		for (int note = PianoLayout::FIRST; note <= PianoLayout::LAST; ++note)
			if (PianoLayout::isBlack(note) == black && keyBounds(note).contains(position))
				return note;
	return -1;
}

void PianoKeys::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	const auto dark = juce::Colour(p.obsidian), light = juce::Colour(p.warmWhite).withMultipliedBrightness(0.92f);
	for (const bool black : {false, true})
		for (int note = PianoLayout::FIRST; note <= PianoLayout::LAST; ++note)
		{
			if (PianoLayout::isBlack(note) != black)
				continue;
			const auto key = keyBounds(note);
			const int module = lit[static_cast<std::size_t>(note)];
			const auto still = black ? dark : light.withMultipliedBrightness(answered[static_cast<std::size_t>(note)] ? 1.0f : SILENT);
			const int droner = drones.moduleOfKey(note);
			g.setColour(module >= 0 ? ui::moduleColour(module) : drones.sounds(note) ? ui::moduleColour(droner) : mouths.sounds(note) ? ui::moduleColour(mouths.moduleOf(note)) : note == hand.note() ? juce::Colour(p.gold) : still);
			g.fillRoundedRectangle(key, CORNER);
			if (droner != DroneMarks::NOBODY)
			{
				g.setColour(drones.sounds(note) ? light : ui::moduleColour(droner));
				g.fillRoundedRectangle(key.reduced(TAB_ASIDE * key.getWidth(), 0.0f).withTrimmedBottom(black ? TAB_LOW : TAB_LOW + NAME_ROOM).removeFromBottom(TAB), 0.5f * TAB);
			}
			if (black)
			{
				g.setColour(juce::Colour(p.darkGrey));
				g.drawRoundedRectangle(key.reduced(0.5f), CORNER, 1.0f);
			}
			else if (note % instrument::OCTAVE_SEMITONES == 0)
			{
				g.setColour(dark.withAlpha(0.8f));
				g.setFont(juce::FontOptions(12.0f));
				g.drawFittedText(juce::String(instrument::Tuning::noteName(note)), key.withTop(key.getBottom() - 17.0f).toNearestInt(), juce::Justification::centred, 1, 0.6f);
			}
			mouths.paint(g, note, key);
			paintLetter(g, note, key);
		}
}

void PianoKeys::press(int note, float velocity)
{
	if (note == hand.note())
		return;
	if (note >= 0)
		hand.press(note, velocity);
	else
		hand.lift();
	repaint();
}

void PianoKeys::mouseDrag(const juce::MouseEvent &e)
{
	const int note = keyAt(e.position);
	if (note < 0)
		return press(-1, 0.0f);
	const auto key = keyBounds(note);
	press(note, juce::jlimit(0.15f, 1.0f, (e.position.y - key.getY()) / key.getHeight() + 0.1f)); // stronger towards the edge
}
