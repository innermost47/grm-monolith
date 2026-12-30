// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <vector>
#include "light/LogosLine.h"
#include "models/light/PetalLook.hpp"
#include "style/Inlay.h"

// Eight petals inlaid in one piece of wood, whose edge is the line of Logos. Their roots meet in the middle, and nothing else is drawn:
// the wood tells by its tone what is as written. Every pixel knows once and for all where it stands in its petal, and those of a petal
// where they stand under its outline until it bends, so that what lives can be drawn again at each refresh of the screen.
class MandalaInlay
{
public:
	static constexpr int PETALS = instrument::light::LogosLine::PETALS;
	static constexpr float DISC = 0.915f, ROOT = 0.183f; // where a petal ends, of half its side; where it starts from, of that
	static constexpr float TURN = juce::MathConstants<float>::twoPi;

	bool make(int side, float scale, const Inlay::Matter &matter);				  // lays it out again. True when it had to
	void paint(int petal, const PetalLook &look);
	void border(const instrument::light::LogosLine &line);

	const juce::Image &image() const { return picture; }
	static float axis(int petal) { return instrument::light::LogosLine::angleOf(petal) * TURN; } // from the top, clockwise
	// Where a place of the outline stands, as a share of half the side. side: -1 or 1.
	static juce::Point<float> placeOf(int petal, float place, float height, int side);
	static int petalAt(juce::Point<float> fromCentre); // -1 outside; the same shares

private:
	struct Ink
	{
		float r, g, b;
	};
	struct Dot // a pixel of a petal
	{
		int at;
		float height, side, arc; // shares of the petal; px from its axis to its edge there
		Ink wood;				 // what lies under
	};
	struct Cell // where a pixel reads the figure of its petal
	{
		int at;
		float up, along, narrow; // shares of a cell; 1 / arc
	};
	struct Inner // a pixel within the outline of a petal, or on it
	{
		int at, level; // the second: its place in the tables of what rises
		Cell cell;
		float inside, height; // px from the outline; where the surface of what fills it stands there
		Ink wood;
	};
	struct Cut // what an outline makes of a petal
	{
		std::vector<float> outline; // what it was made for; empty: nothing yet
		std::vector<Inner> dots;
	};
	enum class Shown : char
	{
		Nothing,
		Wood,
		Line
	};
	struct Rim // a pixel that the edge may cross
	{
		int at, stop;
		float part, reach; // between two stops of the line; px from the centre
		Ink wood;
		Shown shown;
	};
	struct Moving;
	static constexpr int SLICES = 256, LEVELS = 640;

	static Ink ink(juce::Colour colour);
	static Ink mix(const Ink &from, const Ink &to, float share) { return {from.r + share * (to.r - from.r), from.g + share * (to.g - from.g), from.b + share * (to.b - from.b)}; }
	static void put(juce::uint8 *pixels, int at, const Ink &colour, float alpha = 1.0f);
	static Cell cellOf(const Dot &dot);
	Ink woodAt(const Dot &dot, const instrument::light::PetalFigure::Field &field) const;
	void cut(int petal, const std::vector<float> &outline); // the wood round it is laid again

	int width = 0;
	float span = 1.0f, fine = 1.0f; // px: from the root to the tip of a petal; how wide a line of one point is
	Inlay::Matter made{};
	juce::Image picture;
	std::array<std::vector<Dot>, PETALS> petals;
	std::array<Cut, PETALS> cuts;
	std::vector<Rim> rims;
};
