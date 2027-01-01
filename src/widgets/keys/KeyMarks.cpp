// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/keys/KeyMarks.h"

namespace
{
	constexpr float FOOT = 3.0f, NAME = 14.0f, LETTER = 14.0f, TAB = 5.0f, GAP = 1.0f; // px
	constexpr float TAB_LOW = 6.0f, TAB_ASIDE = 0.2f;								   // over the foot, and of the width
	constexpr float SIGNS = FOOT + LETTER + GAP;									   // the line of the vowels, over the letters and still under the black keys
}

KeyMarks::KeyMarks(juce::Rectangle<float> key, Wanted wanted) : rest(key.withTrimmedBottom(FOOT)), whole(key), isBlack(wanted.black)
{
	const auto take = [this](float height)
	{
		const auto taken = rest.removeFromBottom(height);
		rest.removeFromBottom(GAP);
		return taken;
	};
	if (wanted.name)
		name = take(NAME);
	if (wanted.letter)
		letter = take(LETTER);
	if (!wanted.tab)
		return;
	rest.setBottom(juce::jmin(rest.getBottom(), key.getBottom() - TAB_LOW - (wanted.black ? 0.0f : NAME))); // on one line too, where nothing is in the way
	tab = take(TAB).reduced(TAB_ASIDE * key.getWidth(), 0.0f);
}

juce::Rectangle<float> KeyMarks::sign(float height) const
{
	const float line = isBlack ? rest.getBottom() : juce::jmin(rest.getBottom(), whole.getBottom() - SIGNS);
	return rest.withBottom(juce::jmax(rest.getY(), line)).removeFromBottom(height);
}
