// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/changes/LiveChangeTest.h"
#include <algorithm>
#include <cstdio>
#include <map>
#include "support/measure/ChangeJudge.h"
#include "support/measure/SideBySide.hpp"
#include "support/reference/TestPart.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		constexpr double AT = ChangeJudge::AT, LASTS = ChangeJudge::LASTS;

		// A knob and where it goes, or the choice of a menu.
		struct Turn
		{
			std::string id, what;
			std::vector<Settings> steps;
		};

		// Every knob there is, as the application itself lists them: what is added to it is here too. Each a third of its travel further,
		// each choice of a menu. Thorough: a small step and a hand too.
		std::vector<Turn> turns(const ChangeScene &scene)
		{
			std::vector<Turn> all;
			const bool thorough = TestPart::current().thorough;
			for (const auto &knob : ParameterRegistry::definitions())
			{
				const bool module = knob.id.size() > 3 && knob.id[0] == 'm' && knob.id[2] == '_';
				if (knob.session || (!scene.whole && !(module && knob.id[1] == '1'))) // the room, the mixer and the other modules, where there are some
					continue;
				const float now = scene.sound.get(knob.id, knob.defaultValue);
				const auto add = [&](const std::string &how, std::vector<Settings> steps)
				{
					if (TestPart::current().looksAt(scene.name + ", " + knob.id + how))
						all.push_back({knob.id, knob.id + how, std::move(steps)});
				};
				const auto to = [&](float value) { return ChangeStage::with(scene.sound, {{knob.id, value}}); };
				if (knob.type != ParamType::Float)
				{
					const int count = static_cast<int>(knob.max) + 1, most = thorough ? count : std::min(count, 4);
					for (int i = 0; i < most; ++i)
						if (const int choice = count <= most ? i : i * (count - 1) / (most - 1); choice != static_cast<int>(now + 0.5f))
							add(" = " + std::to_string(choice), {to(static_cast<float>(choice))});
					continue;
				}
				const float travel = knob.travelOf(now), way = travel > 0.6f ? -1.0f : 1.0f;
				add(" at once", {to(knob.valueAt(travel + way * 0.3f))});
				if (!thorough)
					continue;
				add(" a little", {to(knob.valueAt(travel + way * 0.02f))});
				std::vector<Settings> hand;
				for (int i = 1; i <= 8; ++i)
					hand.push_back(to(knob.valueAt(travel + way * 0.3f * static_cast<float>(i) / 8.0f)));
				add(" by hand", hand);
			}
			return all;
		}

		// Those that do something under these notes. Most do nothing, and no list says which: they are turned all together, and when the sound
		// stays the same to the last bit none of them has a say; otherwise each half is tried in its turn.
		std::vector<Turn> telling(const ChangeScene &scene, const std::vector<float> &before, const std::vector<Turn> &all)
		{
			using Group = std::vector<const Turn *>;
			std::vector<Group> groups;
			std::map<std::string, std::size_t> met;
			for (const auto &turn : all) // a knob only once in each
			{
				const auto round = met[turn.id]++;
				if (round >= groups.size())
					groups.emplace_back();
				groups[round].push_back(&turn);
			}
			Group found;
			while (!groups.empty())
			{
				const auto tells = sideBySide(static_cast<int>(groups.size()), [&](int i)
				{
					auto sound = scene.sound;
					for (const auto *turn : groups[static_cast<std::size_t>(i)])
						sound.values[turn->id] = turn->steps.back().get(turn->id, 0.0f);
					return static_cast<int>(ChangeStage::play(scene.sound, {sound}, AT, 0.01, LASTS, scene.playing, &before, true) != before);
				});
				std::vector<Group> halves;
				for (std::size_t i = 0; i < groups.size(); ++i)
				{
					const auto &group = groups[i];
					const auto middle = group.begin() + static_cast<std::ptrdiff_t>(group.size() / 2);
					if (tells[i] == 0)
						continue;
					if (group.size() == 1)
						found.push_back(group.front());
					else
					{
						halves.emplace_back(group.begin(), middle);
						halves.emplace_back(middle, group.end());
					}
				}
				groups = std::move(halves);
			}
			std::vector<Turn> kept;
			for (const auto &turn : all)
				if (std::find(found.begin(), found.end(), &turn) != found.end())
					kept.push_back(turn);
			return kept;
		}

		// Keys let go, then pressed again while the sound dies away: the end of a note is no stroke, and the next one is like the first.
		bool letGo(const ChangeScene &scene, const std::vector<float> &held)
		{
			auto playing = scene.playing;
			playing.held = AT;
			playing.again = AT + 0.25;
			const auto heard = ChangeStage::play(scene.sound, {}, AT, 0.01, LASTS, playing);
			const double floor = ChangeStage::peak(heard, 0.0, AT) + ChangeJudge::UNHEARD;
			double when = 0.0;
			const double end = ChangeStage::crackle(heard, AT, playing.again, std::max(ChangeStage::bend(held, AT - 0.05, AT + 0.15), floor), &when);
			const double next = ChangeStage::crackle(heard, playing.again, LASTS, std::max(ChangeStage::bend(held, 0.0, LASTS - playing.again), floor));
			const bool quiet = end <= ChangeJudge::MOST_CRACKLE && next <= ChangeJudge::MOST_CRACKLE;
			std::printf("  %s %s: a key let go crackles %.1f dB (after %.2f ms), pressed again %.1f dB\n", quiet ? "      " : "[FAIL]", scene.name.c_str(), end, when, next);
			return quiet;
		}

		// Changed before anything sounds, an instrument plays its first note as one that was always so.
		bool arrives(const ChangeScene &scene)
		{
			constexpr double FIRST = 0.3, WINDOW = 0.05, SAME = 1.0; // s, s, dB
			auto playing = scene.playing;
			playing.first = FIRST;
			double most = 0.0;
			std::string worst;
			for (const char *id : {"m1_size", "m1_material", "m1_tension"})
			{
				const auto &all = ParameterRegistry::definitions();
				const auto &knob = *std::find_if(all.begin(), all.end(), [id](const ParamDef &one) { return one.id == id; });
				const float now = scene.sound.get(id, knob.defaultValue), travel = knob.travelOf(now);
				const auto turned = ChangeStage::with(scene.sound, {{id, knob.type == ParamType::Float ? knob.valueAt(travel > 0.6f ? travel - 0.3f : travel + 0.3f) : now > 0.5f ? 0.0f : 1.0f}});
				const auto heard = ChangeStage::play(scene.sound, {turned}, 0.05, 0.01, LASTS, playing), alone = ChangeStage::play(turned, {}, 0.05, 0.01, LASTS, playing);
				const double floor = ChangeStage::peak(alone, FIRST, LASTS) - 40.0;
				for (double t = FIRST; t < LASTS - WINDOW; t += WINDOW)
					if (const double apart = std::abs(std::max(floor, ChangeStage::peak(heard, t, t + WINDOW)) - std::max(floor, ChangeStage::peak(alone, t, t + WINDOW))); apart > most)
					{
						most = apart;
						worst = id;
					}
			}
			std::printf("  %s %s: changed in the silence, the next note is %.2f dB away from what it should be %s\n", most <= SAME ? "      " : "[FAIL]", scene.name.c_str(), most, worst.c_str());
			return most <= SAME;
		}
	}

	bool LiveChangeTest::run()
	{
		bool ok = true;
		int place = 0;
		for (const auto &scene : ChangeScenes::all())
		{
			if (!TestPart::current().holds(place++))
				continue;
			const auto all = turns(scene);
			if (all.empty()) // nothing asked for here
				continue;
			const auto before = ChangeJudge::still(scene);
			if (ChangeStage::peak(before, 0.0, LASTS) < -90.0)
			{
				std::printf("  [FAIL] %s makes no sound: nothing can be heard of its changes\n", scene.name.c_str());
				ok = false;
				continue;
			}
			ok &= letGo(scene, before);
			ok &= arrives(scene);
			const auto tried = telling(scene, before, all);
			ok &= ChangeJudge::report(sideBySide(static_cast<int>(tried.size()), [&](int i) { const auto &turn = tried[static_cast<std::size_t>(i)]; return ChangeJudge::judge(scene, before, turn.what, turn.steps); }),
									  scene.name + " (" + std::to_string(all.size()) + " tried)");
		}
		return ok;
	}
}
