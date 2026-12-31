// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/speech/SoundChips.h"
#include "core/player/speech/SpokenSounds.h"
#include "models/window/ui.hpp"

using instrument::SpokenSounds;
using instrument::Syllable;

namespace
{
	constexpr float WIDE = 30.0f, EMPTY = 20.0f, GAP = 4.0f, CORNER = 6.0f, SIGN = 15.0f;
	const juce::String PUFF = juce::String::fromUTF8("\xca\xb0"), LONG = juce::String::fromUTF8("\xcb\x90");
}

SoundChips::SoundChips(juce::Colour colour) : ink(colour)
{
	setName("Sounds of the syllable");
	setTooltip("Click a sound to change it below. A plus takes one more consonant, before the vowel or after it.");
}

const Syllable::Group &SoundChips::group(const Syllable &syllable, Part part) { return part == Part::Before ? syllable.before : part == Part::Vowel ? syllable.vowels : syllable.after; }

std::vector<SoundChips::Chip> SoundChips::chips() const
{
	std::vector<Chip> all;
	if (!there)
		return all;
	for (const auto part : {Part::Before, Part::Vowel, Part::After})
	{
		const auto &sounds = group(said, part);
		const auto plus = [&](int at) { all.push_back({{part, at}, -1, false, false, true, {0.0f, 0.0f, EMPTY, 0.0f}}); };
		int count = 0;
		while (count < Syllable::MOST && sounds[static_cast<std::size_t>(count)].which >= 0)
			++count;
		if (part == Part::Before && count < Syllable::MOST) // a new one comes just before the vowel
		{
			for (int i = 0; i < count; ++i)
				all.push_back({{part, i}, sounds[static_cast<std::size_t>(i)].which, sounds[static_cast<std::size_t>(i)].puffed, sounds[static_cast<std::size_t>(i)].drawn, false, {0.0f, 0.0f, WIDE, 0.0f}});
			plus(count);
			continue;
		}
		for (int i = 0; i < std::max(count, part == Part::Vowel ? 1 : 0); ++i)
			all.push_back({{part, i}, sounds[static_cast<std::size_t>(i)].which, sounds[static_cast<std::size_t>(i)].puffed, sounds[static_cast<std::size_t>(i)].drawn, false, {0.0f, 0.0f, WIDE, 0.0f}});
		if (part == Part::After && count < Syllable::MOST)
			plus(count);
	}
	float wanted = -GAP;
	for (const auto &chip : all)
		wanted += chip.area.getWidth() + GAP;
	const float share = juce::jmin(1.0f, static_cast<float>(getWidth()) / juce::jmax(1.0f, wanted));
	float x = 0.0f;
	for (auto &chip : all)
	{
		const float width = chip.area.getWidth() * share;
		chip.area = {x, 0.0f, width, static_cast<float>(getHeight())};
		x += width + GAP * share;
	}
	return all;
}

juce::Rectangle<float> SoundChips::boundsOf(Place place) const
{
	for (const auto &chip : chips())
		if (chip.place == place)
			return chip.area;
	return {};
}

void SoundChips::show(const Syllable *syllable, Place place)
{
	const Syllable now = syllable != nullptr ? *syllable : Syllable{};
	if (std::exchange(there, syllable != nullptr) == (syllable != nullptr) && said == now && chosen == place)
		return;
	said = now;
	chosen = place;
	repaint();
}

void SoundChips::light(int sound)
{
	if (std::exchange(lit, sound) != sound)
		repaint();
}

void SoundChips::mouseDown(const juce::MouseEvent &e)
{
	for (const auto &chip : chips())
		if (chip.area.contains(e.position) && onChoose)
			return onChoose(chip.place);
}

void SoundChips::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	for (const auto &chip : chips())
	{
		const bool vowel = chip.place.part == Part::Vowel, sounding = lit >= 0 && chip.sound == lit, on = chip.place == chosen;
		const auto box = chip.area.reduced(1.0f);
		g.setColour(sounding ? ink : vowel ? ink.withMultipliedSaturation(0.75f).withMultipliedBrightness(0.6f) : juce::Colour(p.charcoalLight).withAlpha(chip.empty ? 0.4f : 1.0f));
		g.fillRoundedRectangle(box, CORNER);
		if (on)
		{
			g.setColour(juce::Colour(p.goldLight));
			g.drawRoundedRectangle(box, CORNER, 1.8f);
		}
		g.setColour(juce::Colour(sounding ? p.obsidian : chip.empty ? p.mediumGrey : p.warmWhite));
		g.setFont(juce::FontOptions(SIGN, chip.empty ? juce::Font::plain : juce::Font::bold));
		const auto sign = chip.empty ? juce::String("+") : chip.sound < 0 ? juce::String("...") : juce::String::fromUTF8(SpokenSounds::at(chip.sound).symbol) + (chip.puffed ? PUFF : juce::String()) + (chip.drawn ? LONG : juce::String());
		g.drawText(sign, box, juce::Justification::centred, false);
	}
}
