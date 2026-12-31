// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/speech/VowelBoard.h"
#include "core/player/speech/MouthTable.h"
#include "core/player/speech/SpokenSounds.h"
#include "core/player/speech/VowelMap.h"
#include "models/speech/MouthKey.hpp"
#include "models/window/ui.hpp"

using instrument::SpokenSounds;
using instrument::VowelMap;

namespace
{
	constexpr float SIDE = 26.0f, TOP = 20.0f, FOOT = 34.0f, DOT = 14.0f, SIGN = 15.0f, SMALL = 11.0f;
	constexpr int ROUND_EDGE[] = {6, 5, 4, 3, 2, 1, 0}; // the white keys, around the map
	constexpr std::size_t TRAIL = 24;
}

VowelBoard::VowelBoard(juce::Colour colour) : ink(colour)
{
	setName("Vowels");
	setTooltip("Press a vowel to hear it, and drag to go to the others: every place between two of them is a vowel too");
}

juce::Rectangle<float> VowelBoard::map() const { return getLocalBounds().toFloat().withTrimmedLeft(SIDE).withTrimmedRight(SIDE).withTrimmedTop(TOP).withTrimmedBottom(FOOT); }

juce::Point<float> VowelBoard::placeOf(instrument::VowelSpot at) const { return map().getRelativePoint(static_cast<float>(at.across) / 255.0f, static_cast<float>(at.down) / 255.0f); }

instrument::VowelSpot VowelBoard::under(juce::Point<float> position) const
{
	const auto area = map();
	const auto step = [](float share) { return static_cast<std::uint8_t>(juce::roundToInt(255.0f * juce::jlimit(0.0f, 1.0f, share))); };
	return {step((position.x - area.getX()) / area.getWidth()), step((position.y - area.getY()) / area.getHeight())};
}

void VowelBoard::light(int vowel)
{
	const auto &table = instrument::MouthTable::all();
	if (const int key = table.vowelKey(vowel); key >= 0) // by the nose, it stands at the same place
		vowel = table.vowel(key, false);
	if (std::exchange(lit, vowel) != vowel)
		repaint();
}

void VowelBoard::mouseDrag(const juce::MouseEvent &e)
{
	if (!onDrag)
		return;
	const auto spot = under(e.position);
	if (!held)
		trail.clear();
	held = true;
	trail.push_back(placeOf(spot));
	if (trail.size() > TRAIL)
		trail.erase(trail.begin());
	onDrag(spot);
	repaint();
}

void VowelBoard::mouseUp(const juce::MouseEvent &)
{
	if (!std::exchange(held, false))
		return;
	trail.clear();
	if (onLeave)
		onLeave();
	repaint();
}

void VowelBoard::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	juce::Path edge;
	for (const int index : ROUND_EDGE)
	{
		const auto at = placeOf(VowelMap::spot(index));
		edge.isEmpty() ? edge.startNewSubPath(at) : edge.lineTo(at);
	}
	edge.closeSubPath();
	g.setColour(ink.withAlpha(0.08f));
	g.fillPath(edge);
	g.setColour(juce::Colour(p.darkGrey).withAlpha(0.6f));
	g.strokePath(edge, juce::PathStrokeType(1.5f));
	for (int i = 0; i < VowelMap::count(); ++i)
	{
		const auto at = placeOf(VowelMap::spot(i));
		const auto place = juce::Rectangle<float>(2.0f * DOT, 2.0f * DOT).withCentre(at);
		const auto sign = juce::String::fromUTF8(SpokenSounds::at(VowelMap::vowel(i)).symbol);
		const bool key = i < instrument::MouthKey::VOWELS, on = VowelMap::vowel(i) == lit && !held;
		if (key || on)
		{
			g.setColour(on ? ink : juce::Colour(p.charcoalLight));
			g.fillEllipse(place);
		}
		g.setFont(juce::FontOptions(key ? SIGN : SIGN - 2.0f, key ? juce::Font::bold : juce::Font::plain));
		g.setColour(juce::Colour(on ? p.obsidian : key ? p.warmWhite : p.coolGrey));
		g.drawText(sign, place, juce::Justification::centred, false);
	}
	for (std::size_t i = 0; i < trail.size(); ++i)
	{
		const float share = static_cast<float>(i + 1) / static_cast<float>(trail.size()), size = i + 1 == trail.size() ? 9.0f : 5.0f * share;
		g.setColour((i + 1 == trail.size() ? juce::Colour(p.warmWhite) : ink).withAlpha(share));
		g.fillEllipse(juce::Rectangle<float>(size, size).withCentre(trail[i]));
	}
	g.setFont(juce::FontOptions(SMALL));
	g.setColour(juce::Colour(p.mediumGrey));
	const auto foot = getLocalBounds().removeFromBottom(16);
	g.drawText("tongue in front", foot, juce::Justification::centredLeft, false);
	g.drawText("mouth open", foot, juce::Justification::centred, false);
	g.drawText("tongue at the back", foot, juce::Justification::centredRight, false);
}
