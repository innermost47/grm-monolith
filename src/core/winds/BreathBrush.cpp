// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/winds/BreathBrush.h"
#include <algorithm>
#include <cmath>
#include "core/engine/CoreConstants.hpp"
#include "core/rolls/PhraseEdit.h"
#include "core/winds/BreathHandConstants.hpp"
#include "core/winds/FluteConstants.hpp"

namespace instrument
{
	namespace
	{
		constexpr double RISE = 0.08;	// quarters, for the breath to be there
		constexpr float OVER = 0.12f;	// over the line, so that no flute hesitates
		constexpr float ASIDE = 0.02f;	// what a vibrato keeps from it
		constexpr int A_TURN = 12;		// points
		constexpr double LOOK = 1.0 / 64.0; // quarters
	}

	float BreathBrush::breathAt(const Phrase &phrase, double time)
	{
		const auto &curve = phrase.curve(BREATH_LANE);
		return curve.empty() ? static_cast<float>(breathhand::ASKED) : Phrase::valueAt(curve, time, false);
	}

	void BreathBrush::climb(Phrase &phrase, double from, double to, bool stopped)
	{
		from = std::clamp(from, 0.0, phrase.length);
		to = std::clamp(to, 0.0, phrase.length);
		if (to - from < PHRASE_MIN_NOTE)
			return;
		const float high = std::min(1.0f, static_cast<float>(flutes::CLIMBS_AT[stopped]) + OVER), before = breathAt(phrase, from), after = breathAt(phrase, to);
		const double rise = std::min(RISE, 0.25 * (to - from));
		PhraseEdit::write(phrase, BREATH_LANE, from, to, {{from, before}, {from + rise, std::max(high, before)}, {to - rise, std::max(high, after)}, {to, after}});
	}

	void BreathBrush::calm(Phrase &phrase, double from, double to)
	{
		constexpr auto asked = static_cast<float>(breathhand::ASKED);
		PhraseEdit::write(phrase, BREATH_LANE, std::max(0.0, from), std::min(to, phrase.length), {{std::max(0.0, from), asked}, {std::min(to, phrase.length), asked}});
	}

	void BreathBrush::vibrato(Phrase &phrase, double from, double to, float depth, double rate, double secondsPerQuarter, bool stopped)
	{
		from = std::clamp(from, 0.0, phrase.length);
		to = std::clamp(to, 0.0, phrase.length);
		const double turns = (to - from) * secondsPerQuarter * rate;
		if (to - from < PHRASE_MIN_NOTE || turns <= 0.0)
			return;
		const int count = std::max(4, static_cast<int>(std::ceil(turns * A_TURN)));
		const float climbs = static_cast<float>(flutes::CLIMBS_AT[stopped]) - ASIDE, falls = static_cast<float>(flutes::FALLS_AT[stopped]) + ASIDE;
		Phrase::Curve points;
		bool up = false;
		for (int i = 0; i <= count; ++i)
		{
			const double share = static_cast<double>(i) / count, time = from + share * (to - from), seconds = share * (to - from) * secondsPerQuarter;
			const float base = breathAt(phrase, time);
			up = base > climbs + ASIDE || (up && base > falls - ASIDE);
			const double comes = std::min({1.0, seconds / flutes::VIBRATO_COMES, 4.0 * (1.0 - share) * turns}); // and goes with its last quarter of a turn
			const float now = base + depth * static_cast<float>(comes * std::sin(2.0 * PI * seconds * rate));
			points.push_back({time, std::clamp(up ? std::max(now, std::min(base, falls)) : std::min(now, std::max(base, climbs)), 0.0f, 1.0f)});
		}
		PhraseEdit::write(phrase, BREATH_LANE, from, to, points);
	}

	std::vector<BreathMark> BreathBrush::climbed(const Phrase &phrase, const PhraseNote &note, bool stopped)
	{
		std::vector<BreathMark> spans;
		const auto &curve = phrase.curve(BREATH_LANE);
		if (curve.empty() || std::none_of(curve.begin(), curve.end(), [&](const auto &p) { return p.value > flutes::CLIMBS_AT[stopped]; }))
			return spans;
		bool up = false;
		for (double t = note.start; t < note.end(); t += LOOK)
		{
			const float breath = Phrase::valueAt(curve, t, false);
			const bool now = breath > (up ? flutes::FALLS_AT[stopped] : flutes::CLIMBS_AT[stopped]);
			if (now && !up)
				spans.push_back({t, 0.0});
			if (now)
				spans.back().length = std::min(t + LOOK, note.end()) - spans.back().start;
			up = now;
		}
		return spans;
	}
}
