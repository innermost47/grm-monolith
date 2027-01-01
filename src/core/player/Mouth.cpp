// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/Mouth.h"
#include <algorithm>
#include <cmath>
#include <iterator>
#include "core/engine/CoreConstants.hpp"
#include "core/player/MouthAnatomy.hpp"
#include "models/winds/Singer.hpp"

namespace instrument
{
	namespace
	{
		using namespace anatomy;
		constexpr double SECTION = AIRWAY_LENGTH / AIRWAY_SECTIONS; // cm

		double interpolated(const double (&values)[AIRWAY_SECTIONS], double place)
		{
			const double x = std::clamp(place - 0.5, 0.0, AIRWAY_SECTIONS - 1.0);
			const int i = std::min(static_cast<int>(x), AIRWAY_SECTIONS - 2);
			return values[i] + (x - i) * (values[i + 1] - values[i]);
		}

		double areaOf(double width) { return 0.25 * PI * width * width; }

		constexpr MouthBuild WOMAN{WOMAN_EPILARYNX, WOMAN_PHARYNX, WOMAN_MOUTH, WOMAN_AREA};

		// Each region of the man's airway takes the length of theirs.
		AirwayShape built(const AirwayShape &man, const MouthBuild &theirs, double pushed)
		{
			const double mouth = MOUTH + pushed, pharynx = man.step * AIRWAY_SECTIONS - EPILARYNX - mouth;
			const double throat = EPILARYNX * theirs.larynx, neck = pharynx * theirs.throat;
			AirwayShape other;
			other.step = (throat + neck + mouth * theirs.mouth) / AIRWAY_SECTIONS;
			for (int i = 0; i < AIRWAY_SECTIONS; ++i)
			{
				const double x = (i + 0.5) * other.step;
				const double place = x < throat ? x / theirs.larynx
					: x < throat + neck ? EPILARYNX + (x - throat) / theirs.throat : EPILARYNX + pharynx + (x - throat - neck) / theirs.mouth;
				other.area[i] = interpolated(man.area, place / man.step) * theirs.area;
			}
			other.velum = man.velum < EPILARYNX + pharynx ? throat + (man.velum - EPILARYNX) * theirs.throat
				: throat + neck + (man.velum - EPILARYNX - pharynx) * theirs.mouth;
			return other;
		}

		// The tube above the folds, to that share of its section.
		void narrow(AirwayShape &shape, double share)
		{
			for (int i = 0; i < AIRWAY_SECTIONS; ++i)
			{
				const double inside = std::clamp(0.5 + (EPILARYNX - (i + 0.5) * shape.step) / TUBE_EDGE, 0.0, 1.0);
				shape.area[i] *= 1.0 + inside * (share - 1.0);
			}
		}

		void resize(AirwayShape &shape, double length, double area)
		{
			shape.step *= length;
			shape.velum *= length;
			for (double &a : shape.area)
				a *= area;
		}
	}

	AirwayShape Mouth::airway(int person, const MouthGesture &g)
	{
		auto shape = airway(person == SingerMan ? MouthBuild{} : WOMAN, g);
		if (person == SingerChild)
			resize(shape, CHILD_LENGTH, CHILD_AREA);
		return shape;
	}

	AirwayShape Mouth::airway(const MouthBuild &build, const MouthGesture &g)
	{
		const double jaw = JAW.at(g.jaw), top = TONGUE.at(g.tongue), height = TONGUE_HEIGHT.at(g.height), lips = LIPS.at(g.lips) + jaw, sunk = LARYNX.at(g.larynx);

		double hump[AIRWAY_SECTIONS], held[AIRWAY_SECTIONS], raised = 0.0, whole = 0.0;
		for (int i = 0; i < AIRWAY_SECTIONS; ++i)
		{
			const double u = i + 0.5, x = (u - top) / (u < top ? TONGUE_BEHIND : TONGUE_AHEAD);
			held[i] = std::clamp((u - LARYNX_TUBE) / TONGUE_ROOT, 0.0, 1.0) * std::clamp((LIP_PLACE - u) / TONGUE_TIP, 0.0, 1.0);
			hump[i] = held[i] * std::exp(-x * x);
			raised += hump[i];
			whole += held[i];
		}
		double width[AIRWAY_SECTIONS];
		for (int i = 0; i < AIRWAY_SECTIONS; ++i)
		{
			const double u = i + 0.5;
			// The tongue is water: what it heaps up here, it takes from elsewhere.
			const double open = WALLS[i] + jaw * std::max(0.0, (u - JAW_HINGE) / (LIP_PLACE - JAW_HINGE)) - height * (hump[i] - held[i] * raised / whole);
			const double lip = std::clamp((u - LIP_PLACE + 1.5) / 2.5, 0.0, 1.0);
			const double over = open + lip * (lips - open) - GROOVE;
			width[i] = GROOVE + 0.5 * (over + std::sqrt(over * over + GROOVE_CORNER));
		}

		AirwayShape shape;
		const double throat = VELUM_PLACE * SECTION, pushed = LIPS_PUSHED * g.push, step = (AIRWAY_LENGTH + sunk + pushed) / AIRWAY_SECTIONS;
		const double lipped = sunk + LIP_PLACE * SECTION, lipLength = (AIRWAY_SECTIONS - LIP_PLACE) * SECTION; // where they begin, what they are long at rest
		shape.step = 0.01 * step;
		shape.velum = 0.01 * (throat + sunk);
		for (int i = 0; i < AIRWAY_SECTIONS; ++i)
		{
			const double x = (i + 0.5) * step;
			shape.area[i] = areaOf(interpolated(width, x < throat + sunk ? x / (throat + sunk) * VELUM_PLACE : x < lipped ? (x - sunk) / SECTION
				: LIP_PLACE + (x - lipped) / (lipLength + pushed) * (AIRWAY_SECTIONS - LIP_PLACE)));
		}
		if (g.ring > 0.0)
			narrow(shape, std::pow(NARROWEST_TUBE, g.ring));
		const bool man = build.larynx == 1.0 && build.throat == 1.0 && build.mouth == 1.0 && build.area == 1.0;
		return man ? shape : built(shape, build, 0.01 * pushed);
	}

	MouthGesture Mouth::pouting(const MouthGesture &g)
	{
		auto out = g;
		out.push = std::clamp((LIPS_ROUND - g.lips) / (LIPS_ROUND - LIPS_PURSED), 0.0, 1.0);
		out.larynx += out.push * LIPS_PUSHED / (LARYNX.from - LARYNX.to);
		return out;
	}

	AirwayShape Mouth::blowing(int person, const MouthGesture &g)
	{
		auto shape = airway(person, g);
		shape.sealed = true;
		return shape;
	}

	AirwayShape Mouth::nose(int person, double narrowed)
	{
		double total = 0.0;
		for (const auto &part : NOSE)
			total += part.length;
		AirwayShape shape;
		shape.step = 0.01 * total / AIRWAY_SECTIONS;
		int now = 0;
		double end = NOSE[0].length;
		for (int i = 0; i < AIRWAY_SECTIONS; ++i)
		{
			while (100.0 * (i + 0.5) * shape.step > end && now + 1 < static_cast<int>(std::size(NOSE)))
				end += NOSE[++now].length;
			const bool wings = now + 1 == static_cast<int>(std::size(NOSE));
			shape.area[i] = NOSE[now].volume / NOSE[now].length * (wings ? narrowed : 1.0);
			shape.folded[i] = NOSE[now].surface / NOSE[now].length / (2.0 * std::sqrt(PI * shape.area[i])) - 1.0;
		}
		// No measure by sex or age was found: a nose follows the size of its mouth (estimate).
		if (person != SingerMan)
			resize(shape, std::sqrt(WOMAN_AREA), WOMAN_AREA);
		if (person == SingerChild)
			resize(shape, CHILD_LENGTH, CHILD_AREA);
		return shape;
	}

	AirwayPockets Mouth::pockets(int person, const MouthBuild &build)
	{
		const double smaller = person == SingerChild ? CHILD_LENGTH : 1.0;
		auto one = person == SingerMan ? MAN_POCKET : WOMAN_POCKET;
		one.depth *= smaller;
		one.volume *= smaller * smaller * smaller;
		AirwayPockets both;
		MouthGesture rest;
		rest.larynx = LARYNX.from / (LARYNX.from - LARYNX.to);
		both.at = static_cast<int>(POCKET_PLACE * build.larynx / airway(build, rest).step);
		both.step = 0.01 * one.depth / AirwayPockets::PARTS;
		for (int i = 0; i < AirwayPockets::PARTS; ++i)
			both.area[i] = AirwayPockets::SIDES * one.volume * POCKET_FUNNEL[i] / (100.0 * both.step);
		both.opening = 1.5 * both.area[0] - 0.5 * both.area[1];
		const double wide = 2.0 * std::sqrt(both.opening / (AirwayPockets::SIDES * PI)); // cm
		both.reach = 0.01 * (0.5 * POCKET_LIP / wide * smaller * smaller + POCKET_END * 0.5 * wide);
		return both;
	}

	double Mouth::velarOpening(int person, const MouthGesture &g)
	{
		const double open = std::max(0.0, g.velum);
		return VELAR_OPENING * open * open * (person == SingerMan ? 1.0 : WOMAN_AREA) * (person == SingerChild ? CHILD_AREA : 1.0);
	}

	MouthGesture Mouth::vowel(double place)
	{
		const double position = std::clamp(place, 0.0, 1.0) * (VOWELS - 1);
		const int from = std::min(static_cast<int>(position), VOWELS - 2);
		return VOWEL_GESTURES[from].towards(VOWEL_GESTURES[from + 1], position - from);
	}
}
