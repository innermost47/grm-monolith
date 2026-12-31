// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/measure/ChangeJudge.h"
#include <algorithm>
#include <cstdio>
#include <optional>
#include "core/drones/DroneConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		constexpr float SILENT = -60.0f; // dB, a fader brought down

		// What is louder than its limit and is no fault: each with its reason, and as few as can be. Whatever is not here has to be quiet.
		struct Known
		{
			const char *scene, *knob;
			double crackle; // dB
		};
		constexpr Known KNOWN[] = {
			// A plain string, struck, whose bridge becomes the curve of a jawari: it buzzes as it lands there.
			{"Struck String", "m1_body_kind", 8.0},
		};

		// Strings that become more than three times as thick and land on the curve of a jawari buzz against it before they rest there, as
		// nothing else does: 14 dB over the sounds before and after (piano strings on a tanpura, 24/12/2026).
		constexpr double LANDING = 15.0, THICKER = 3.0;
		bool lands(const Settings &from, const std::vector<Settings> &steps)
		{
			return std::any_of(steps.begin(), steps.end(), [&from](const Settings &step)
			{
				const auto choice = [&step](const char *id) { return static_cast<int>(step.get(id, 0.0f)); };
				return choice("m1_geom") == GEOM_STRING && step.get("m1_thickness", 0.0f) > THICKER * from.get("m1_thickness", 0.0f) &&
					bridge::topOf(choice("m1_string_bridge"), choice("m1_string_set"), choice("m1_body_kind"), choice("m1_body_carrier")).jawari;
			});
		}

		// A knob on its way goes through all that lies between: so much of its travel from one setting to the next, its menus already chosen.
		Settings between(const Settings &from, const Settings &to, float share)
		{
			auto one = to;
			for (const auto &knob : ParameterRegistry::definitions())
				if (knob.type == ParamType::Float)
				{
					const float left = from.get(knob.id, knob.defaultValue), right = to.get(knob.id, knob.defaultValue);
					if (left != right)
						one.values[knob.id] = knob.valueAt(knob.travelOf(left) + share * (knob.travelOf(right) - knob.travelOf(left)));
				}
			return one;
		}

		// dB, a module that the artist makes louder while its last note dies away.
		double louder(const Settings &from, const std::vector<Settings> &steps)
		{
			double most = 0.0;
			for (const auto &step : steps)
				for (int m = 0; m < NUM_MODULES; ++m)
				{
					const auto id = ParameterRegistry::modulePrefix(m) + "gain";
					most = std::max(most, static_cast<double>(step.get(id, 0.0f) - from.get(id, 0.0f)));
				}
			return most;
		}

		// The same motion, twice as fast, bends four times as much: dB for each semitone a pitch rises.
		constexpr double BENDS_WITH_PITCH = 40.0 * 0.30102999566398 / 12.0;
		double rises(const Settings &from, const std::vector<Settings> &steps)
		{
			double most = 0.0;
			for (const auto &step : steps)
				for (int m = 0; m < NUM_MODULES; ++m)
				{
					const auto id = ParameterRegistry::modulePrefix(m) + "pitch";
					most = std::max(most, static_cast<double>(step.get(id, 0.0f) - from.get(id, 0.0f)));
				}
			return most * BENDS_WITH_PITCH;
		}
	}

	namespace
	{
		constexpr const char *PREFIXES[] = {"m1_", "m2_", "m3_", "m4_"};

		// A module that holds drones and becomes another instrument lets them go, and whoever plays it enters again with the new one: that
		// is a stroke, as any entrance is, and is heard against the same entrance by itself. The scene in which it does, the others silent.
		std::optional<Settings> enters(const Settings &from, const Settings &to)
		{
			for (const std::string prefix : PREFIXES)
			{
				const auto changed = [&](const char *id) { return from.get(prefix + id, 0.0f) != to.get(prefix + id, 0.0f); };
				if (to.get(prefix + drones::ON_ID, 0.0f) < 0.5f || !(changed("exciter") || changed("geom")))
					continue;
				auto alone = to;
				for (const std::string other : PREFIXES)
					if (other != prefix)
						alone.values[other + "gain"] = SILENT;
				return alone;
			}
			return std::nullopt;
		}
	}

	double ChangeJudge::allowed(const std::string &what)
	{
		for (const auto &one : KNOWN)
			if (what.find(one.scene) == 0 && what.find(one.knob) != std::string::npos)
				return one.crackle;
		return MOST_CRACKLE;
	}

	ChangeJudge::Fault ChangeJudge::judge(const ChangeScene &scene, const std::vector<float> &before, const std::string &what, const std::vector<Settings> &steps, double every)
	{
		const auto name = scene.name + ", " + what;
		const auto heard = ChangeStage::play(scene.sound, steps, AT, every, LASTS, scene.playing, &before);
		if (heard == before)
			return {name};
		const double last = AT + 0.15 + every * static_cast<double>(steps.size() - 1);
		const double loudest = std::max(ChangeStage::peak(before, 0.0, LASTS), ChangeStage::peak(heard, 0.0, AT));
		const double gain = louder(scene.sound, steps);
		double bends = ChangeStage::bend(before, AT - 0.05, last) + rises(scene.sound, steps) + gain, top = ChangeStage::peak(before, AT - 0.05, LASTS) + gain;
		const auto fault = [&]
		{
			const double level = ChangeStage::peak(heard, AT, LASTS);
			Fault one{name};
			one.allowed = lands(scene.sound, steps) ? LANDING : allowed(name);
			one.crackle = ChangeStage::crackle(heard, AT, last, std::max(bends, loudest + UNHEARD), &one.when, ChangeStage::period(scene.playing));
			one.thump = level < loudest + UNHEARD ? -200.0 : level - top;
			return one;
		};
		auto found = fault();
		constexpr double PAST_ATTACK = 0.05; // s
		// It may be how this one sounds, for keys that reach it. A body that drains its strings faster finds them as strong as they were
		// for the other one: its level is that of all its note, past the attack.
		const auto isHow = [&](Settings sound)
		{
			for (int m = 0; m < NUM_MODULES; ++m)
				for (const char *reach : {"key_low", "key_high", "keyboard"})
					sound.values[ParameterRegistry::modulePrefix(m) + reach] = scene.sound.get(ParameterRegistry::modulePrefix(m) + reach, 0.0f);
			const auto steady = ChangeStage::play(sound, {}, AT, every, LASTS, scene.playing);
			bends = std::max(bends, ChangeStage::bend(steady, AT - 0.05, last));
			top = std::max(top, ChangeStage::peak(steady, PAST_ATTACK, LASTS));
			found = fault();
		};
		if (const auto entrance = enters(scene.sound, steps.back()); entrance && found.heard())
		{
			const auto entered = ChangeStage::play(*entrance, {}, AT, every, LASTS, scene.playing);
			bends = std::max(bends, ChangeStage::bend(entered, 0.0, LASTS));
			top = std::max(top, ChangeStage::peak(entered, 0.0, LASTS));
			found = fault();
		}
		for (auto step = steps.rbegin(); step != steps.rend() && found.heard(); ++step)
			isHow(*step);
		for (std::size_t i = steps.size(); i-- > 0;)
			for (const float share : {0.5f, 0.25f, 0.75f, 0.125f, 0.375f, 0.625f, 0.875f})
				if (found.heard())
					isHow(between(i > 0 ? steps[i - 1] : scene.sound, steps[i], share));
		return found;
	}

	bool ChangeJudge::report(std::vector<Fault> faults, const std::string &name)
	{
		std::sort(faults.begin(), faults.end(), [](const Fault &a, const Fault &b) { return std::max(a.crackle, a.thump) > std::max(b.crackle, b.thump); });
		int bad = 0;
		for (const auto &one : faults)
			if (const bool heard = one.heard(); heard || one.crackle > 0.0 || one.thump > 1.0)
			{
				bad += heard;
				std::printf("  %s %s: crackles %.1f dB (after %.2f ms), thumps %.1f dB\n", heard ? "[FAIL]" : "      ", one.what.c_str(), one.crackle, one.when, one.thump);
			}
		std::printf("  %s: %d changes, %d heard\n", name.c_str(), static_cast<int>(faults.size()), bad);
		return bad == 0;
	}
}
