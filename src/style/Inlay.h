// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "../light/OrnamentFigure.h"

// An ornament cut in wood and inlaid round a mouth: what moves is a piece of another matter, what stays still a thread between them. It
// is made once, asleep and awake, so that an energy can wake it from its mouth to its rim. The hearts of its pieces wake apart.
class Inlay
{
public:
	struct Cut
	{
		double mouth;	   // share of the radius
		std::size_t modes; // the most it is cut by
	};
	static constexpr Cut DIAL{0.5, 4}, SEAL{0.14, 3}; // round a number, alone and tiny
	struct Matter
	{
		juce::Colour wood, pale, piece, heart, thread; // pale: what the wood turns to where it sleeps; heart: where it moves most
		bool operator==(const Matter &other) const { return wood == other.wood && pale == other.pale && piece == other.piece && heart == other.heart && thread == other.thread; }
	};

	static Matter worn(juce::Colour piece); // the wood and the gold of the skin, with pieces of that colour
	void make(const instrument::light::OrnamentFigure &figure, const Cut &cut, juce::Rectangle<float> place, float scale, const Matter &matter);
	void paint(juce::Graphics &g, float pieces, float hearts, float turned) const; // how far each is awake, 0 to 1; angle in radians

private:
	juce::Path disc(double share) const;
	void wake(juce::Graphics &g, const juce::Image &image, float share) const;
	Cut shape = SEAL;
	juce::Rectangle<float> area;
	juce::Image asleep, awake, hearts;
};
