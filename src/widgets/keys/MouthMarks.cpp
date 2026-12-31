// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/keys/MouthMarks.h"
#include "PluginProcessor.h"
#include "core/midi/KeyRangeConstants.hpp"
#include "core/modules/ModulePower.hpp"
#include "core/modules/ParameterRegistry.h"
#include "core/player/speech/MouthTable.h"
#include "core/player/speech/SpokenSounds.h"
#include "core/winds/VocalConstants.hpp"
#include "models/bodies/ExciterType.hpp"
#include "models/window/ui.hpp"
#include "widgets/keys/PianoLayout.h"

using namespace instrument;

namespace
{
	constexpr const char *BODY_ID = "geom", *EXCITER_ID = "exciter", *KEYBOARD_ID = "keyboard";
	constexpr const char *PLACES[MouthKey::PLACES] = {"lips", "teeth", "ridge", "behind", "palate", "soft", "throat"};
	constexpr const char *WAYS[MouthKey::WAYS] = {"voice", "nose", "narrow", "sides", "roll", "breath", "draw"};
	constexpr float STRIPE = 4.0f, NAME = 11.0f, SIGN = 14.0f, FOOT = 6.0f;
}

MouthMarks::MouthMarks(UiContext &context) : ui(context), watch(context.state)
{
	for (int m = 0; m < NUM_MODULES; ++m)
		for (const auto *id : {vocal::MOUTH_KEYS_ID, vocal::STYLE_ID, EXCITER_ID, BODY_ID, power::ID, KEYBOARD_ID, keyrange::LOW_ID, keyrange::HIGH_ID})
			watch.add(juce::String(ParameterRegistry::modulePrefix(m)) + id);
	said.fill(MouthTable::NONE);
	read();
}

void MouthMarks::read()
{
	owner.fill(NOBODY);
	for (int m = NUM_MODULES - 1; m >= 0; --m) // the first of them has the names
	{
		const juce::String prefix(ParameterRegistry::modulePrefix(m));
		const auto value = [&](const char *id) { return ui.state.getRawParameterValue(prefix + id)->load(); };
		const bool there = value(vocal::MOUTH_KEYS_ID) >= 0.5f && value(KEYBOARD_ID) >= 0.5f && juce::roundToInt(value(EXCITER_ID)) == ExciterVoice && juce::roundToInt(value(vocal::STYLE_ID)) == vocal::Words
			&& power::soundingBody(value(power::ID), juce::roundToInt(value(BODY_ID))) != GEOM_OFF;
		speaks[static_cast<std::size_t>(m)] = there;
		const auto [low, high] = std::minmax(juce::roundToInt(value(keyrange::LOW_ID)), juce::roundToInt(value(keyrange::HIGH_ID)));
		for (int key = MouthKey::FIRST; there && key < MouthKey::SINGS; ++key)
			if (key >= low && key <= high)
				owner[static_cast<std::size_t>(key)] = m;
	}
}

bool MouthMarks::takes(int module, int key) const
{
	return speaks[static_cast<std::size_t>(module)] && MouthTable::keyOf(key).role != MouthKey::Role::Note;
}

bool MouthMarks::moved()
{
	const bool turned = watch.moved();
	if (turned)
		read();
	std::array<int, NUM_MODULES> now;
	for (int m = 0; m < NUM_MODULES; ++m)
		now[static_cast<std::size_t>(m)] = speaks[static_cast<std::size_t>(m)] ? ui.processor.says(m) : MouthTable::NONE;
	if (std::exchange(said, now) == now)
		return turned;
	lit.fill(false);
	for (const int sound : said)
	{
		if (sound == MouthTable::NONE)
			continue;
		const bool vowel = SpokenSounds::at(sound).vowel;
		const auto stroke = vowel ? MouthTable::Stroke{} : MouthTable::all().find(sound);
		const unsigned places = MouthTable::placesOf(stroke), ways = MouthTable::waysOf(stroke);
		const int open = vowel ? MouthTable::all().vowelKey(sound) : MouthTable::NONE;
		for (int key = MouthKey::FIRST; key < MouthKey::SINGS; ++key)
		{
			const auto [role, which] = MouthTable::keyOf(key);
			lit[static_cast<std::size_t>(key)] |= role == MouthKey::Role::Vowel ? which == open : ((role == MouthKey::Role::Place ? places : ways) >> which & 1u) != 0;
		}
	}
	return true;
}

void MouthMarks::paint(juce::Graphics &g, int key, juce::Rectangle<float> area) const
{
	const int module = moduleOf(key);
	if (module == NOBODY)
		return;
	const auto &p = ui::palette();
	const auto [role, which] = MouthTable::keyOf(key);
	const bool black = PianoLayout::isBlack(key), vowel = role == MouthKey::Role::Vowel;
	const auto ink = ui::moduleColour(module);
	g.setColour(sounds(key) ? juce::Colour(p.obsidian).withAlpha(0.4f) : vowel ? ink : black ? ink.withAlpha(0.7f) : juce::Colour(p.gold));
	g.fillRect(area.withHeight(STRIPE));
	g.setColour(juce::Colour(black && !sounds(key) ? p.warmWhite : p.obsidian));
	if (vowel)
	{
		g.setFont(juce::FontOptions(SIGN, juce::Font::bold));
		g.drawText(juce::String::fromUTF8(SpokenSounds::at(MouthTable::all().vowel(which, false)).symbol), area.withTrimmedBottom(FOOT + (black ? 0.0f : SIGN)).removeFromBottom(SIGN + 2.0f), juce::Justification::centred, false);
		return;
	}
	// A key is narrow: its name goes up along it.
	const auto text = area.withTrimmedTop(STRIPE + 2.0f).withTrimmedBottom(black || key % OCTAVE_SEMITONES != 0 ? FOOT : FOOT + SIGN); // a C has its own name too
	const juce::Graphics::ScopedSaveState saved(g);
	g.addTransform(juce::AffineTransform::rotation(-juce::MathConstants<float>::halfPi, text.getX(), text.getBottom()));
	g.setFont(juce::FontOptions(NAME));
	g.drawText(role == MouthKey::Role::Place ? PLACES[which] : WAYS[which], juce::Rectangle<float>(text.getX(), text.getBottom(), text.getHeight(), text.getWidth()), juce::Justification::centredLeft, false);
}
