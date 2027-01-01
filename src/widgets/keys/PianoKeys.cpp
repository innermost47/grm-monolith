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
#include "style/TuningTint.h"

namespace
{
	constexpr float CORNER = 3.0f, SILENT = 0.45f; // of the brightness of a key that plays nothing
	constexpr float LETTER = 13.0f; // px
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
	tuner.fill(-1);
	chosen = ui.view.module.load();
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
	{
		const juce::String prefix(instrument::ParameterRegistry::modulePrefix(m));
		const auto read = [&](const char *id) { return ui.state.getRawParameterValue(prefix + id)->load(); };
		if (read(KEYBOARD_ID) < 0.5f || instrument::power::soundingBody(read(instrument::power::ID), juce::roundToInt(read(BODY_ID))) == instrument::GEOM_OFF)
			continue;
		if (read(instrument::drones::ON_ID) >= 0.5f) // its keys are marked on their own
			continue;
		const auto [low, high] = std::minmax(juce::roundToInt(read(instrument::keyrange::LOW_ID)), juce::roundToInt(read(instrument::keyrange::HIGH_ID)));
		for (int key = low; key <= high; ++key)
		{
			const auto k = static_cast<std::size_t>(key);
			answered[k] = true;
			if (tuner[k] < 0 || m == chosen)
				tuner[k] = m;
		}
	}
	for (int key = 0; key < static_cast<int>(answered.size()); ++key)
		answered[static_cast<std::size_t>(key)] |= drones.moduleOfKey(key) != DroneMarks::NOBODY;
}

void PianoKeys::frame(double)
{
	if (!isShowing())
		return;
	const bool starts = drones.moved();
	bool changed = heard.moved() | starts | (chosen != ui.view.module.load());
	if (changed)
		listen();
	changed |= mouths.moved();
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
		if (const auto &now = ui.modules.shiftsOf(m); shifts[static_cast<std::size_t>(m)] != now)
		{
			shifts[static_cast<std::size_t>(m)] = now;
			changed = true;
		}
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

juce::juce_wchar PianoKeys::letterOf(int note) const
{
	const auto *alone = ui.processor.standalone();
	return alone != nullptr ? alone->computer.letterOf(note) : 0;
}

KeyMarks PianoKeys::marksOf(int note) const
{
	const bool black = PianoLayout::isBlack(note);
	return {keyBounds(note), {black, !black && note % instrument::OCTAVE_SEMITONES == 0, letterOf(note) != 0, drones.moduleOfKey(note) != DroneMarks::NOBODY}};
}

// The letter of the computer that plays it, faint while a view keeps the letters for itself.
void PianoKeys::paintLetter(juce::Graphics &g, int note, juce::Rectangle<float> place) const
{
	const auto &p = ui::palette();
	g.setColour((PianoLayout::isBlack(note) ? juce::Colour(p.gold) : juce::Colour(p.obsidian)).withAlpha(lettersFree ? 1.0f : 0.3f));
	g.setFont(juce::FontOptions(LETTER, juce::Font::bold));
	g.drawFittedText(juce::String::charToString(letterOf(note)).toUpperCase(), place.toNearestInt(), juce::Justification::centred, 1, 0.5f);
}

float PianoKeys::shiftOf(int note) const
{
	const int droner = drones.moduleOfKey(note), module = droner != DroneMarks::NOBODY ? droner : tuner[static_cast<std::size_t>(note)];
	return module < 0 || mouths.moduleOf(note) != MouthMarks::NOBODY ? 0.0f : TuningShifts::at(shifts[static_cast<std::size_t>(module)], note);
}

juce::String PianoKeys::getTooltip()
{
	const int note = keyAt(getMouseXYRelative().toFloat());
	if (const auto mouth = note < 0 ? juce::String() : mouths.nameOf(note); mouth.isNotEmpty())
		return juce::String(instrument::Tuning::noteName(note)) + ", of the mouth: " + mouth;
	const auto shift = note < 0 ? juce::String() : TuningShifts::said(shiftOf(note));
	return shift.isEmpty() ? juce::String() : juce::String(instrument::Tuning::noteName(note)) + ", " + shift + " from equal temperament";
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
			const auto marks = marksOf(note);
			const int module = lit[static_cast<std::size_t>(note)];
			const auto still = black ? dark : light.withMultipliedBrightness(answered[static_cast<std::size_t>(note)] ? 1.0f : SILENT);
			const int droner = drones.moduleOfKey(note);
			g.setColour(module >= 0 ? ui::moduleColour(module) : drones.sounds(note) ? ui::moduleColour(droner) : mouths.sounds(note) ? ui::moduleColour(mouths.moduleOf(note)) : note == hand.note() ? juce::Colour(p.gold) : still);
			g.fillRoundedRectangle(key, CORNER);
			TuningTint::wash(g, key, CORNER, shiftOf(note));
			if (droner != DroneMarks::NOBODY)
			{
				g.setColour(drones.sounds(note) ? light : ui::moduleColour(droner));
				g.fillRoundedRectangle(marks.tab, 0.5f * marks.tab.getHeight());
			}
			if (black)
			{
				g.setColour(juce::Colour(p.darkGrey));
				g.drawRoundedRectangle(key.reduced(0.5f), CORNER, 1.0f);
			}
			else if (!marks.name.isEmpty())
			{
				g.setColour(dark.withAlpha(0.8f));
				g.setFont(juce::FontOptions(12.0f));
				g.drawFittedText(juce::String(instrument::Tuning::noteName(note)), marks.name.toNearestInt(), juce::Justification::centred, 1, 0.6f);
			}
			mouths.paint(g, note, key, marks);
			if (!marks.letter.isEmpty())
				paintLetter(g, note, marks.letter);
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
