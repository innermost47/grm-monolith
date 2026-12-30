// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/changes/LiveDiceTest.h"
#include <cstdio>
#include <random>
#include <utility>
#include "support/measure/ChangeJudge.h"
#include "support/measure/SideBySide.hpp"
#include "support/reference/TestPart.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		constexpr int DRAWS = 400, MANY = 4000; // the second with --thorough

		using Move = std::pair<std::string, float>; // a knob and its value

		// Each draw is the same from one day to the next: "--about 'draw 57,'" plays that one alone.
		struct Draw
		{
			ChangeScene scene;
			int number;
			std::vector<std::vector<Move>> steps; // the knobs moved together, then the next ones
			double every; // s, between them
		};

		Draw draw(int number)
		{
			std::mt19937 dice(static_cast<unsigned>(number) + 1);
			const auto whole = [&dice](int from, int to) { return from + static_cast<int>(dice() % static_cast<unsigned>(to - from + 1)); }; // the same everywhere, unlike the distributions of the library
			const auto share = [&whole] { return static_cast<float>(whole(0, 1000)) / 1000.0f; };
			const auto &all = ChangeScenes::all();
			Draw one{all[static_cast<std::size_t>(whole(0, static_cast<int>(all.size()) - 1))], number, {}, 0.01 * whole(1, 6)};
			auto &playing = one.scene.playing;
			playing.keys.clear();
			for (int i = whole(1, 4); i > 0; --i)
				playing.keys.push_back(whole(36, 84));
			playing.force = 0.3f + 0.7f * share();
			playing.pedal = whole(0, 2) == 0;
			if (whole(0, 3) == 0)
				playing.held = 0.05 * whole(1, 6);

			std::vector<const ParamDef *> knobs;
			for (const auto &knob : ParameterRegistry::definitions())
				if (!knob.session && ChangeScenes::heard(one.scene, knob))
					knobs.push_back(&knob);
			for (int step = whole(1, 3); step > 0; --step)
			{
				auto &moves = one.steps.emplace_back();
				for (int i = whole(1, 8); i > 0; --i)
				{
					const auto &knob = *knobs[static_cast<std::size_t>(whole(0, static_cast<int>(knobs.size()) - 1))];
					moves.push_back({knob.id, knob.type == ParamType::Float ? knob.valueAt(share()) : static_cast<float>(whole(0, static_cast<int>(knob.max)))});
				}
			}
			return one;
		}

		ChangeJudge::Fault judge(const Draw &one, const std::vector<float> &before)
		{
			auto sound = one.scene.sound;
			std::vector<Settings> steps;
			std::string what = "draw " + std::to_string(one.number) + ",";
			for (const auto &moves : one.steps)
			{
				what += steps.empty() ? "" : " then";
				for (const auto &[id, value] : moves)
				{
					sound.values[id] = value;
					what += " " + id + "=" + std::to_string(value).substr(0, 6);
				}
				steps.push_back(sound);
			}
			return ChangeJudge::judge(one.scene, before, what, steps, one.every);
		}

		// One that is heard, without all that has nothing to do with it: what is left is the culprit.
		ChangeJudge::Fault culprit(Draw one, const std::vector<float> &before, ChangeJudge::Fault fault)
		{
			for (std::size_t step = 0; step < one.steps.size(); ++step)
				for (std::size_t i = 0; i < one.steps[step].size();)
				{
					auto fewer = one;
					fewer.steps[step].erase(fewer.steps[step].begin() + static_cast<std::ptrdiff_t>(i));
					if (auto still = judge(fewer, before); still.heard())
					{
						one = std::move(fewer);
						fault = std::move(still);
					}
					else
						++i;
				}
			return fault;
		}
	}

	bool LiveDiceTest::run()
	{
		std::vector<int> mine;
		for (int number = 0; number < (TestPart::current().thorough ? MANY : DRAWS); ++number)
			if (TestPart::current().holds(number) && TestPart::current().looksAt("draw " + std::to_string(number) + ","))
				mine.push_back(number);
		return ChangeJudge::report(sideBySide(static_cast<int>(mine.size()), [&](int i)
		{
			const auto one = draw(mine[static_cast<std::size_t>(i)]);
			const auto before = ChangeJudge::still(one.scene);
			auto fault = judge(one, before);
			return fault.heard() ? culprit(one, before, std::move(fault)) : fault;
		}), "thrown at random");
	}
}
