// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "CharacterSketch.h"
#include "characters/CharacterDrawings.h"

namespace
{
	struct Entry
	{
		const char *name;
		character::Draw draw; // none: the player
	};
	constexpr Entry ENTRIES[] = {{"Player", nullptr}, {"Brush circle", character::drawEnso}, {"Stones", character::drawStones}, {"Reeds", character::drawReeds}, {"Lantern", character::drawLantern}};
	static_assert(std::size(ENTRIES) == instrument::CharacterCount);
}

const juce::StringArray &CharacterSketch::names()
{
	static const juce::StringArray all = []
	{
		juce::StringArray list;
		for (const auto &entry : ENTRIES)
			list.add(entry.name);
		return list;
	}();
	return all;
}

juce::Rectangle<float> CharacterSketch::bodyOf(juce::Rectangle<float> area)
{
	return juce::Rectangle<float>(60.0f, 30.0f, MusicianSketch::WIDTH - 120.0f, MusicianSketch::HEIGHT - 40.0f).transformedBy(MusicianSketch::placedIn(area));
}

void CharacterSketch::paint(juce::Graphics &g, juce::Rectangle<float> area, int character, const ui::MusicianPose &pose)
{
	const auto draw = ENTRIES[juce::jlimit(0, instrument::CharacterCount - 1, character)].draw;
	if (draw == nullptr)
		return MusicianSketch(pose).paint(g, area);
	MusicianSketch::Brush brush(g, MusicianSketch::placedIn(area), pose.colour);
	if (!pose.playing)
		g.beginTransparencyLayer(0.4f);
	draw(brush, pose);
	if (!pose.playing)
		g.endTransparencyLayer();
}
