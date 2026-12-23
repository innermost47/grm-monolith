// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PianoKeys.h"
#include "../PluginProcessor.h"
#include "../core/KeyRangeConstants.hpp"
#include "../core/ModulePower.hpp"
#include "../core/ParameterRegistry.h"
#include "../core/Tuning.h"
#include "../models/ui.hpp"

namespace
{
	constexpr float CORNER = 3.0f, SILENT = 0.45f; // of the brightness of a key that plays nothing
	constexpr const char *KEYBOARD_ID = "keyboard", *BODY_ID = "geom";
}

PianoKeys::PianoKeys(UiContext &context) : ui(context), heard(context.state)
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
		const auto [low, high] = std::minmax(juce::roundToInt(read(instrument::keyrange::LOW_ID)), juce::roundToInt(read(instrument::keyrange::HIGH_ID)));
		std::fill(answered.begin() + low, answered.begin() + high + 1, true);
	}
}

void PianoKeys::frame(double)
{
	if (!isShowing())
		return;
	bool changed = heard.moved();
	if (changed)
		listen();
	std::array<int, 128> now;
	now.fill(-1);
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
		for (int voice = 0; voice < instrument::RENDER_VOICES; ++voice)
			if (const int key = juce::roundToInt(ui.processor.roomNote(m, voice)); key >= 0 && key < static_cast<int>(now.size()))
				now[static_cast<std::size_t>(key)] = m;
	changed |= std::exchange(lit, now) != now;
	if (changed)
		repaint();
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
			g.setColour(module >= 0 ? ui::moduleColour(module) : note == pressed ? juce::Colour(p.gold) : still);
			g.fillRoundedRectangle(key, CORNER);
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
		}
}

void PianoKeys::press(int note, float velocity)
{
	if (note == pressed)
		return;
	if (pressed >= 0)
		ui.processor.screenKeys().play(pressed, 0.0f);
	pressed = note;
	if (note >= 0)
		ui.processor.screenKeys().play(note, velocity);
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
