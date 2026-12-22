// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/GestureShapes.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include "core/GestureTargets.h"
#include "core/PhraseEdit.h"

namespace instrument
{
	namespace
	{
		using Context = ShapeContext;
		constexpr double PULSE = 0.25;			// quarters a beat, a toot or a bar mark stays on
		constexpr double ACCENT_DECAY = 0.16;	// quarters: 80 ms at 120 BPM
		constexpr double TONGUE_GLIDE = 0.05;	// quarters: 25 ms at 120 BPM
		constexpr double SYLLABLE_OPEN = 0.7;	// share of a syllable that sounds
		constexpr double BARK = 0.36;			// quarters: 0.18 s at 120 BPM
		constexpr double HOWL_RISE = 1.0 / 3.0, HOWL_HOLD = 0.6, HOWL_SETTLE = 0.32;
		constexpr double CACKLE_TOP = 0.55;
		constexpr double LIPS_SHUT = 0.2;		// quarters before a P bursts
		constexpr double INHALE = 0.4;			// quarters: 0.2 s at 120 BPM

		double inBeat(const Context &c) { return c.inBar - std::floor(c.inBar); }
		double smooth(double x) { return x * x * (3.0 - 2.0 * x); }

		// A push at each place of the beat, fading until the next.
		double accented(const Context &c, std::initializer_list<double> places)
		{
			double since = 1.0;
			for (const double place : places)
				since = std::min(since, std::fmod(inBeat(c) - place + 1.0, 1.0));
			return std::exp(-since / ACCENT_DECAY);
		}

		// The tongue at each place in turn, gliding from the one before.
		template <std::size_t N>
		double tongued(const Context &c, const std::array<double, N> &tongue)
		{
			const double place = static_cast<double>(N) * inBeat(c);
			const auto k = static_cast<std::size_t>(place) % N;
			const double from = tongue[(k + N - 1) % N], to = tongue[k];
			return from + (to - from) * std::min((place - std::floor(place)) / static_cast<double>(N) / TONGUE_GLIDE, 1.0);
		}

		double howl(const Context &c)
		{
			if (c.x < HOWL_RISE)
				return smooth(c.x / HOWL_RISE);
			return c.x < HOWL_HOLD ? 1.0 : 1.0 - (1.0 - HOWL_SETTLE) * smooth((c.x - HOWL_HOLD) / (1.0 - HOWL_HOLD));
		}

		// A level for each quarter note, given by its place in the phrase.
		double byPlace(double beat)
		{
			auto h = static_cast<std::uint32_t>(static_cast<std::int64_t>(std::floor(beat))) * 2654435761u;
			h ^= h >> 15;
			h *= 2246822519u;
			h ^= h >> 13;
			return static_cast<double>(h) / 4294967295.0;
		}
	}

	const std::vector<GestureShape> &GestureShapes::common()
	{
		static const std::vector<GestureShape> shapes = {
			{"Flat", [](const Context &) { return 1.0; }},
			{"Rise", [](const Context &c) { return c.x; }},
			{"Fall", [](const Context &c) { return 1.0 - c.x; }},
			{"Swell", [](const Context &c) { return 4.0 * c.x * (1.0 - c.x); }},
			{"Dip", [](const Context &c) { return 1.0 - 4.0 * c.x * (1.0 - c.x); }},
			{"Wave, one per bar", [](const Context &c) { return 0.5 - 0.5 * std::cos(2.0 * PI * c.inBar / c.barQuarters); }},
			{"Wave, one per beat", [](const Context &c) { return 0.5 - 0.5 * std::cos(2.0 * PI * inBeat(c)); }},
			{"Beats", [](const Context &c) { return inBeat(c) < PULSE ? 1.0 : 0.0; }},
			{"Offbeats", [](const Context &c) { return inBeat(c) >= 0.5 && inBeat(c) < 0.5 + PULSE ? 1.0 : 0.0; }},
			{"First beat of each bar", [](const Context &c) { return c.inBar < PULSE ? 1.0 : 0.0; }},
			// Three waves whose periods share no multiple within a day of music.
			{"Drift", [](const Context &c) { return 0.5 + (std::sin(1.07 * c.beat) + std::sin(0.618 * c.beat + 1.0) + std::sin(0.2911 * c.beat + 2.0)) / 6.0; }},
			{"A level per beat", [](const Context &c) { return byPlace(c.beat); }}};
		return shapes;
	}

	const std::vector<GestureShape> &GestureShapes::of(int target)
	{
		static const std::vector<GestureShape> none;
		static const std::vector<GestureShape> breath = {
			{"Accents on the beat", [](const Context &c) { return accented(c, {0.0}); }},
			{"Accents off the beat", [](const Context &c) { return accented(c, {0.5}); }},
			{"Accents, eighths", [](const Context &c) { return accented(c, {0.0, 0.5}); }},
			{"Accents, triplets", [](const Context &c) { return accented(c, {0.0, 1.0 / 3.0, 2.0 / 3.0}); }},
			{"Accents, shuffle", [](const Context &c) { return accented(c, {0.0, 2.0 / 3.0}); }},
			{"Accents, sixteenths", [](const Context &c) { return accented(c, {0.0, 0.25, 0.5, 0.75}); }}};
		static const std::vector<GestureShape> tongue = {
			{"Di-ri-di-ri", [](const Context &c) { return tongued<4>(c, {0.9, 0.15, 0.6, 0.2}); }},
			{"Di-ri-di, triplets", [](const Context &c) { return tongued<3>(c, {0.9, 0.15, 0.6}); }},
			{"Wah-wah, eighths", [](const Context &c) { return 0.5 - 0.5 * std::cos(4.0 * PI * inBeat(c)); }}};
		static const std::vector<GestureShape> voice = {
			{"Syllables", [](const Context &c)
			 {
				 const double s = std::sin(PI * std::min(std::fmod(4.0 * inBeat(c), 1.0) / SYLLABLE_OPEN, 1.0));
				 return s * s;
			 }},
			{"Barks", [](const Context &c) { return inBeat(c) < BARK ? std::sin(PI * inBeat(c) / BARK) : 0.0; }},
			{"Howl", [](const Context &c) { return 0.6 + 0.4 * std::sin(PI * c.x); }}};
		static const std::vector<GestureShape> pitch = {
			{"Howl", howl},
			{"Climb and fall", [](const Context &c) { return c.x < CACKLE_TOP ? c.x / CACKLE_TOP : (1.0 - c.x) / (1.0 - CACKLE_TOP); }},
			{"Barks, falling", [](const Context &c) { return inBeat(c) < BARK ? 1.0 - smooth(inBeat(c) / BARK) : 0.0; }}};
		static const std::vector<GestureShape> toot = {
			{"Last beat of each bar", [](const Context &c) { return c.inBar >= c.barQuarters - 1.0 && inBeat(c) < PULSE ? 1.0 : 0.0; }}};
		static const std::vector<GestureShape> nose = {
			{"Breath before each bar", [](const Context &c) { return c.inBar >= c.barQuarters - INHALE ? 1.0 : 0.0; }},
			{"Breath every other bar", [](const Context &c) { return c.bar % 2 == 1 && c.inBar >= c.barQuarters - INHALE ? 1.0 : 0.0; }}};
		// The lips shut a little before the beat, and let go on it.
		static const std::vector<GestureShape> burst = {
			{"P on each beat", [](const Context &c) { return inBeat(c) >= 1.0 - LIPS_SHUT ? 1.0 : 0.0; }},
			{"P off the beat", [](const Context &c) { return inBeat(c) >= 0.5 - LIPS_SHUT && inBeat(c) < 0.5 ? 1.0 : 0.0; }},
			{"P-p-P", [](const Context &c)
			 {
				 const double x = std::fmod(c.inBar, 2.0);
				 return (x >= 2.0 - LIPS_SHUT) || (x >= 0.75 - LIPS_SHUT && x < 0.75) || (x >= 1.5 - LIPS_SHUT && x < 1.5) ? 1.0 : 0.0;
			 }}};
		switch (target)
		{
		case LfoForce: return breath;
		case LfoVowel:
		case LfoJaw:
		case LfoTongue:
		case LfoTongueHeight:
		case LfoLips: return tongue;
		case LfoCall: return voice;
		case LfoCallPitch: return pitch;
		case LfoToot: return toot;
		case LfoNose: return nose;
		case LfoShut: return burst;
		default: return none;
		}
	}

	void GestureShapes::write(Phrase &phrase, int target, const GestureShape &shape, double from, double to, double barQuarters, float low, float high)
	{
		const bool held = GestureTargets::isSwitch(target);
		const int count = std::max(2, static_cast<int>(std::ceil((to - from) * PHRASE_SHAPE_KNOTS)));
		Phrase::Curve knots;
		knots.reserve(static_cast<std::size_t>(count) + 1);
		for (int k = 0; k <= count; ++k)
		{
			Context c;
			c.x = static_cast<double>(k) / count;
			c.beat = from + c.x * (to - from);
			// The last knot is the end of its bar, not the start of the next one.
			const double place = c.beat - (k == count ? 1e-6 : 0.0) + (k == count ? 0.0 : 1e-9);
			c.bar = static_cast<int>(std::floor(place / barQuarters));
			c.inBar = place - c.bar * barQuarters;
			const auto v = static_cast<float>(std::clamp(shape.value(c), 0.0, 1.0));
			const float value = held ? (v >= 0.5f ? 1.0f : 0.0f) : low + v * (high - low);
			if (held && !knots.empty() && knots.back().value == value)
				continue;
			knots.push_back({c.beat, value});
		}
		PhraseEdit::write(phrase, target, from, to, held ? knots : PhraseEdit::simplify(knots, PHRASE_SHAPE_TOLERANCE));
		phrase.arrange();
	}
}
