// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/feel/FeelFlowerTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include "light/LogosLine.h"
#include "light/PetalCurve.h"
#include "light/PetalFigure.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		using light::LogosLine;
		using light::PetalCurve;
		using light::PetalFigure;
		constexpr double REFRESH = 1.0 / 60.0, BAR = 2.0;

		bool check(bool passed, const char *what)
		{
			if (!passed)
				std::printf("    FAILED: %s\n", what);
			return passed;
		}

		bool petals()
		{
			const FeelInput usual;
			auto loud = usual, late = usual, bent = usual;
			loud.gain = FeelInput::amplitude(9.0f);
			late.threshold = FeelInput::amplitude(-20.0f);
			bent.curve = 2.0f;
			const auto as = PetalCurve::heard(usual, 0.0f), more = PetalCurve::heard(loud, 0.0f), less = PetalCurve::heard(late, 0.0f), softer = PetalCurve::heard(bent, 0.0f);
			bool ok = check(more.at(0.4f) > as.at(0.4f) + 0.05f, "Sensitivity widens the petal of an input");
			ok &= check(less.at(PetalCurve::placeOf(FeelInput::amplitude(-24.0f))) < 0.05f && less.at(0.9f) > 0.5f, "Threshold leaves nothing under it");
			ok &= check(softer.at(0.5f) < as.at(0.5f) - 0.05f, "Curve slims it");

			const auto written = PetalCurve::carried({}), held = PetalCurve::carried(FeelRange::of(0.3, 0.6, 0.7));
			ok &= check(std::abs(written.at(0.5f) - PetalCurve::heightOf(0.5f)) < 0.01f, "halfway, a module stands as written");
			ok &= check(std::abs(held.at(0.0f) - PetalCurve::heightOf(0.3f)) < 0.03f && std::abs(held.at(1.0f) - PetalCurve::heightOf(0.7f)) < 0.03f && std::abs(held.at(0.5f) - PetalCurve::heightOf(0.6f)) < 0.03f,
				"Min stands at the shoulders of a petal, Middle halfway, Max at its tip");
			for (const auto &curve : {as, more, less, softer, written, held})
				for (int i = 1; i < 200; ++i)
					ok &= curve.at(static_cast<float>(i) / 200.0f) >= curve.at(static_cast<float>(i - 1) / 200.0f) - 1.0e-5f && curve.at(static_cast<float>(i) / 200.0f) <= 1.0f;
			ok = check(ok, "and none turns back");

			auto glides = written;
			int steps = 0;
			while (glides.approach(held, 0.17f) && steps < 200)
				++steps;
			return ok & check(steps > 5 && steps < 100 && glides == held, "a knob that turns reshapes it without a leap, and it ends there");
		}

		bool figures()
		{
			std::array<float, light::PITCHES> body{}, level{};
			for (const int pitch : {60, 84, 98, 108})
				body[static_cast<std::size_t>(pitch)] = 0.8f;
			const auto figure = std::make_unique<PetalFigure>(body);
			float most = 0.0f;
			for (const float one : figure->resting())
				most = std::max(most, std::abs(one));
			bool ok = check(std::abs(most - 1.0f) < 0.02f && !figure->sound(level, REFRESH) && figure->field() == figure->resting(), "the figure of a body is whole, and still in silence");
			level[84] = 1.0f;
			auto before = figure->field();
			float furthest = 0.0f, leap = 0.0f;
			for (int i = 0; i < 180; ++i)
			{
				ok &= figure->sound(level, REFRESH);
				for (std::size_t k = 0; k < before.size(); ++k)
				{
					leap = std::max(leap, std::abs(figure->field()[k] - before[k]));
					furthest = std::max(furthest, std::abs(figure->field()[k] - figure->resting()[k]));
				}
				before = figure->field();
			}
			ok &= check(furthest > 0.1f && leap < 0.05f, "a mode that sounds makes it swing, and never leap");
			level[84] = 0.0f;
			int rests = 0;
			while (figure->sound(level, REFRESH) && rests < 600)
				++rests;
			return ok & check(rests < 600, "once it is silent it stops moving");
		}

		bool line()
		{
			const auto line = std::make_unique<LogosLine>();
			std::array<float, LogosLine::PETALS> heights{};
			line->dress(2, {0.2f, 0.4f, 0.8f});
			line->dress(5, {0.9f, 0.1f, 0.1f});
			const auto at = [&](double turn) { return line->points()[static_cast<std::size_t>(turn * LogosLine::SLICES) % LogosLine::SLICES]; };
			bool ok = check(line->advance({}, BAR, heights, REFRESH), "it is drawn a first time");
			ok &= check(!line->advance({}, BAR, heights, REFRESH) && !line->pen() && at(0.3).half == 0.0f, "at rest it is a thread, and nothing asks to be drawn");
			// Eight scallops, and it closes.
			int tips = 0;
			const auto &points = line->points();
			float step = 0.0f;
			for (int i = 0; i < LogosLine::SLICES; ++i)
			{
				const float a = points[static_cast<std::size_t>((i + LogosLine::SLICES - 1) % LogosLine::SLICES)].reach, b = points[static_cast<std::size_t>(i)].reach, c = points[static_cast<std::size_t>((i + 1) % LogosLine::SLICES)].reach;
				tips += b > a && b >= c;
				step = std::max(step, std::abs(b - a));
			}
			ok &= check(tips == LogosLine::PETALS && step < 0.001f, "it has a scallop for each petal, and closes without a leap");
			const float asleep = at(LogosLine::angleOf(3)).reach, valley = at(0.25).reach;
			heights[3] = 1.0f;
			line->advance({}, BAR, heights, REFRESH);
			ok &= check(at(LogosLine::angleOf(3)).reach > asleep + 0.02f && at(LogosLine::angleOf(7)).reach < asleep + 0.005f && std::abs(at(0.25).reach - valley) < 0.002f && at(LogosLine::angleOf(3)).reach < 1.0f,
				"a petal that sounds pushes its own scallop, not the one across, and stays in its room");

			// One bar: a firm stroke at a quarter, a soft one of another at three quarters.
			const auto play = [&](double from, double to)
			{
				for (double place = from; place < to; place += REFRESH / BAR)
					line->advance(place, BAR, heights, REFRESH);
			};
			play(0.0, 0.25);
			line->strike(2, 0.3f);
			line->swell(2, 0.9f);
			line->advance(0.25, BAR, heights, REFRESH);
			ok &= check(at(0.262).half == 0.0f && at(0.25).half > 0.5f, "a stroke is not written further than the pen");
			play(0.25, 0.4);
			const auto firm = at(0.25);
			ok &= check(firm.half > 0.6f && firm.ink > 0.9f && std::abs(firm.blue - 0.8f) < 0.01f && at(0.262).half > 0.2f && at(0.6).half == 0.0f, "it is as broad as it was firm, in the colour of who struck");
			play(0.4, 0.75);
			line->strike(5, 0.3f);
			play(0.75, 0.9);
			ok &= check(at(0.75).half < 0.7f && at(0.75).half > 0.4f && at(0.75).red > 0.85f && at(0.25).half < firm.half, "another writes its own, while the first one fades");
			play(0.9, 1.0);
			play(0.0, 0.3);
			ok &= check(at(0.25).half < 0.02f && line->written() == 1, "a bar later, its place is gold again");
			line->advance({}, BAR, heights, 5.0);
			line->advance({}, BAR, heights, REFRESH);
			ok &= check(line->written() == 0 && !line->advance({}, BAR, heights, REFRESH), "and at rest nothing moves any more");
			line->strike(2, 1.0f);
			line->advance({}, BAR, heights, REFRESH);
			return ok & check(at(0.0).half > 0.8f, "played while the song rests, a stroke is written at its top");
		}
	}

	bool FeelFlowerTest::run() { return check(petals(), "petals") & check(figures(), "figures") & check(line(), "line"); }
}
