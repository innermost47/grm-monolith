// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/strings/StringLightTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
#include "core/bodies/BodyConstants.hpp"
#include "core/strings/sympathetic/ChikariConstants.hpp"
#include "core/strings/StringLayout.h"
#include "core/strings/StringSetConstants.hpp"
#include "core/strings/StringSetSolver.h"
#include "core/strings/sympathetic/TarabConstants.hpp"
#include "core/tuning/Tuning.h"
#include "support/stage/LightRig.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		constexpr double EXACT = 1e-3; // of what the same modes add up to, pitch by pitch and string by string
		constexpr float DARK = 1e-3f;  // of the whole: less than the eye sees

		bool expect(bool right, const char *format, double a = 0.0, double b = 0.0, double c = 0.0)
		{
			std::printf("    [%s] ", right ? "ok" : "FAIL");
			std::printf(format, a, b, c);
			std::printf("\n");
			return right;
		}

		LightRig instrumentOf(StringSet set, LightRig::Knobs more = {})
		{
			LightRig::Knobs knobs{{"string_set", static_cast<float>(set)}, {"material", static_cast<float>(courses::INSTRUMENTS[set].material)}, {tarab::ENABLE_ID, 0.0f}, {chikari::ENABLE_ID, 0.0f}};
			knobs.insert(knobs.end(), more.begin(), more.end());
			return LightRig(knobs);
		}

		template <class Strings>
		int brightest(const Strings &strings)
		{
			return static_cast<int>(std::max_element(strings.begin(), strings.end(), [](const auto &a, const auto &b) { return a.power < b.power; }) - strings.begin());
		}

		template <class Strings>
		int lit(const Strings &strings, double whole)
		{
			return static_cast<int>(std::count_if(strings.begin(), strings.end(), [whole](const auto &string) { return string.power > DARK * whole; }));
		}

		// Where they are, from what they are: in order, within the instrument, never crossing.
		bool lies()
		{
			bool ok = true;
			for (int set = ClassicalGuitar; set < StringSetCount; ++set)
			{
				const auto strings = StringLayout::played(static_cast<StringSet>(set));
				bool good = static_cast<int>(strings.size()) == StringSetSolver::count(static_cast<StringSet>(set));
				for (const auto &string : strings)
				{
					good &= string.length >= 0.05 && string.length < 2.2 && string.diameter > 1e-4 && string.diameter < 7e-3 && std::abs(string.over) <= 1.0f && std::abs(string.end) <= 1.0f;
					good &= string.hz >= strings.front().hz && (set == Guzheng) == (string.stands > 0.0f);
					for (const auto &other : strings)
						good &= (string.over < other.over) == (string.end < other.end);
				}
				if (!good)
					ok = expect(false, "the strings of set %.0f lie as they should", set);
			}
			ok = expect(ok, "every set lies in order on its instrument, no string over another");
			const auto drones = StringLayout::drones(Sitar, 0, true);
			ok &= expect(std::abs(drones[0].length / drones[1].length - 1.5) < 0.02 && std::abs(drones[1].length / drones[2].length - 2.0) < 0.02,
						 "the strings of the rhythm end on their pins, %.3f, %.3f and %.3f m from the bridge", drones[0].length, drones[1].length, drones[2].length);
			constexpr int MALKAUNS = 4;
			ok &= expect(StringLayout::drones(Sitar, MALKAUNS, true)[chikari::PANCHAM].length == 0.0, "a raga without Pa leaves the string of Pa out");
			const auto tarabs = StringLayout::sympathetic(Sitar, 0, tarab::DEFAULT_SA, std::vector<int>(tarab::CAPACITY, tarab::AUTOMATIC));
			bool shorter = true;
			int there = 0;
			for (const auto &string : tarabs)
			{
				there += string.length > 0.0 ? 1 : 0;
				for (const auto &other : tarabs)
					if (string.length > 0.0 && other.length > 0.0 && string.hz > 1.01 * other.hz)
						shorter &= string.length < other.length;
			}
			return expect(shorter && there >= 9, "of the %.0f sympathetic strings, the higher the shorter", there) && ok;
		}

		// A sitar plays each key on the highest string that goes down to it, stopped where the pitch says.
		bool eachItsOwn()
		{
			auto rig = instrumentOf(Sitar);
			rig.play(0.1);
			bool ok = expect(lit(rig.light().strings.played, 0.0) == 0, "no string shines in silence");
			for (const int key : {38, 43, 45, 50, 54, 55, 60, 67, 79})
			{
				auto alone = instrumentOf(Sitar);
				alone.engine->noteOn(key, 0.8f);
				alone.play(0.2);
				int wanted = 0;
				while (wanted + 1 < courses::SITAR_COUNT && courses::SITAR_KEYS[wanted + 1] <= key)
					++wanted;
				const auto &strings = alone.light().strings.played;
				const auto &string = strings[static_cast<std::size_t>(wanted)];
				const double length = std::exp2((courses::SITAR_KEYS[wanted] - key) / 12.0), whole = alone.whole();
				ok &= expect(whole > 0.0 && lit(strings, 0.0) == 1 && std::abs(string.power / whole - 1.0) < EXACT && std::abs(string.speaking - length) < 0.01, "key %.0f: string %.0f alone, %.3f of it sounds",
							 key, wanted + 1.0, string.speaking);
			}
			return ok;
		}

		bool together()
		{
			auto rig = instrumentOf(ClassicalGuitar, {{body::KIND_ID, static_cast<float>(BodyGuitar)}});
			for (const int key : courses::GUITAR_KEYS)
				rig.engine->noteOn(key, 0.8f);
			rig.play(0.3);
			const auto &strings = rig.light().strings.played;
			double sum = 0.0, least = 1.0, speaking = 1.0;
			for (int i = 0; i < courses::GUITAR_COUNT; ++i)
			{
				const auto &string = strings[static_cast<std::size_t>(i)];
				sum += string.power / rig.whole();
				least = std::min(least, string.power / rig.whole());
				speaking = std::min(speaking, static_cast<double>(string.speaking));
			}
			return expect(least > DARK && std::abs(sum - 1.0) < EXACT && speaking > 0.999, "six open strings of a guitar shine together, %.4f of its light", sum);
		}

		bool rhythm()
		{
			bool ok = true;
			for (int i = 0; i < chikari::COUNT; ++i)
			{
				auto rig = instrumentOf(Sitar, {{chikari::ENABLE_ID, 1.0f}});
				rig.engine->noteOn(chikari::KEYS[i], 0.8f);
				rig.play(0.2);
				const auto &strings = rig.light().strings;
				ok &= expect(brightest(strings.drones) == i && lit(strings.played, 0.0) == 0 && strings.drones[static_cast<std::size_t>(i)].power > 0.5 * rig.whole(), "rhythm string %.0f shines under its key", i + 1.0);
			}
			return ok;
		}

		// Nobody touches the sympathetic strings: those a note has in common with them answer it.
		bool answers()
		{
			auto rig = instrumentOf(Sitar, {{tarab::ENABLE_ID, 1.0f}});
			rig.engine->noteOn(tarab::DEFAULT_SA, 0.9f);
			rig.play(1.0);
			const auto &strings = rig.light().strings;
			const int first = brightest(strings.sympathetic);
			const auto laid = StringLayout::sympathetic(Sitar, 0, tarab::DEFAULT_SA, std::vector<int>(tarab::CAPACITY, tarab::AUTOMATIC));
			const double ratio = laid[static_cast<std::size_t>(first)].hz / Tuning::noteFrequency(tarab::DEFAULT_SA);
			return expect(strings.sympathetic[static_cast<std::size_t>(first)].power > 0.0f && std::abs(ratio - std::round(ratio)) < 0.01 && std::round(ratio) >= 1.0,
						  "a sympathetic string answers a note that is %.0f time its pitch", ratio);
		}

		// The tanpura that plays by itself: its strokes light its strings one after the other, its two Sa apart.
		bool byItself()
		{
			auto rig = instrumentOf(Tanpura, {{AUTO_TANPURA_ID, 1.0f}});
			rig.roll();
			bool ok = true;
			std::vector<bool> seen(courses::TANPURA_COUNT, false);
			double wait = 0.3;
			for (int stroke = 0; stroke < courses::TANPURA_COUNT; ++stroke)
			{
				rig.play(wait);
				wait = courses::TANPURA_GAPS[stroke];
				seen[static_cast<std::size_t>(courses::TANPURA_ORDER[stroke])] = true;
				const auto &strings = rig.light().strings.played;
				bool right = true;
				for (int i = 0; i < courses::TANPURA_COUNT; ++i)
					right &= (strings[static_cast<std::size_t>(i)].power > 0.0f) == seen[static_cast<std::size_t>(i)];
				ok &= expect(right, "stroke %.0f: string %.0f joins the others", stroke + 1.0, courses::TANPURA_ORDER[stroke] + 1.0);
			}
			return ok;
		}
	}

	bool StringLightTest::run()
	{
		std::printf("--- %s ---\n", name());
		const bool ok = lies() & eachItsOwn() & together() & rhythm() & answers() & byItself();
		std::printf("--- %s: %s\n", name(), ok ? "PASSED" : "FAILED");
		return ok;
	}
}
