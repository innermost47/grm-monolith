// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/ControlEffectTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <future>
#include <string>
#include "core/ModuleControls.h"
#include "core/ParameterRegistry.h"
#include "models/ExciterType.hpp"
#include "models/ModuleGeom.hpp"
#include "models/RenderScenario.hpp"
#include "support/OctaveProfile.h"
#include "support/OfflineRenderer.h"
#include "support/RoomFinishOverrides.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		constexpr int NOTE = 60;
		constexpr double HELD_FROM = 0.05, RELEASE_AT = 1.0, END = 1.6;
		// Three points of travel: a position knob is symmetric (a string plucked at 20 % sounds as at 80 %).
		constexpr double TRAVELS[] = {0.2, 0.5, 0.8};

		struct Played
		{
			const char *name;
			int exciter;
			int geom;
		};
		// The body each exciter plays best, in ExciterType order.
		constexpr Played PLAYED[EXCITER_TYPE_COUNT] = {{"strike", ExciterStrike, GEOM_BAR},	   {"pluck", ExciterPluck, GEOM_STRING},
									 {"bow", ExciterBow, GEOM_STRING},		   {"blow", ExciterBlow, GEOM_OPEN_TUBE},
									 {"reed", ExciterReed, GEOM_CLOSED_TUBE}, {"voice", ExciterVoice, GEOM_VOCAL_TRACT},
									 {"shake", ExciterShake, GEOM_PLATE}};

		// About the smallest change of level a listener hears (Zwicker & Fastl, Psychoacoustics, 2007, ch. 7).
		constexpr double JUST_AUDIBLE_DB = 1.0;

		const char *const KNOBS[] = {"pitch", "size", "thickness", "tension", "shape", "pos", "pickup", "loss",
									 "tilt", "detune", "force", "hardness", "release"};

		const ParamDef &definition(const std::string &id)
		{
			for (const auto &d : ParameterRegistry::definitions())
				if (d.id == id)
					return d;
			static const ParamDef none;
			return none;
		}

		float at(const ParamDef &d, double travel)
		{
			if (d.logScale)
				return static_cast<float>(d.min * std::pow(static_cast<double>(d.max) / d.min, travel));
			return static_cast<float>(d.min + (d.max - d.min) * travel);
		}

		std::vector<float> render(const Played &p, const std::string &knob, float value)
		{
			RenderScenario s;
			s.durationSeconds = END;
			s.parameterOverrides = {{"m1_geom", static_cast<float>(p.geom)}, {"m1_exciter", static_cast<float>(p.exciter)},
									{"m1_out_mix", 1.0f}, {"m2_geom", 0.0f}};
			RoomFinishOverrides::appendDeadest(s.parameterOverrides);
			s.parameterOverrides.push_back({"m1_" + knob, value});
			s.events = {ScenarioEvent::noteOn(0.0, NOTE, 1.0f), ScenarioEvent::noteOff(RELEASE_AT, NOTE)};
			return OfflineRenderer().render(s);
		}

		double effect(const Played &p, const std::string &knob)
		{
			const auto &d = definition("m1_" + knob);
			const auto frame = [](double seconds) { return static_cast<std::size_t>(seconds * DEFAULT_SAMPLE_RATE); };
			std::vector<OctaveProfile> held, tail;
			for (double travel : TRAVELS)
			{
				const auto out = render(p, knob, at(d, travel));
				held.emplace_back(out, DEFAULT_SAMPLE_RATE, frame(HELD_FROM), frame(RELEASE_AT));
				tail.emplace_back(out, DEFAULT_SAMPLE_RATE, frame(RELEASE_AT), frame(END));
			}
			double largest = 0.0;
			for (std::size_t a = 0; a < held.size(); ++a)
				for (std::size_t b = a + 1; b < held.size(); ++b)
					largest = std::max({largest, OctaveProfile::difference(held[a], held[b]), OctaveProfile::difference(tail[a], tail[b])});
			return largest;
		}
	}

	bool ControlEffectTest::run()
	{
		// Every greyed knob, on every body and exciter (keytracked, as a module starts), and the knobs an
		// exciter names (and the loss under a shaker) on the body it plays best. Bodies render in parallel.
		struct Check
		{
			Played played;
			std::string knob;
			bool heard;
		};
		std::vector<Check> checks;
		for (int geom = GEOM_OFF + 1; geom < GEOM_COUNT; ++geom)
			for (int exciter = 0; exciter < EXCITER_TYPE_COUNT; ++exciter)
				for (const char *knob : KNOBS)
					if (!ModuleControls::view(knob, geom, exciter, true).heard)
						checks.push_back({{PLAYED[exciter].name, exciter, geom}, knob, false});
		for (const auto &p : PLAYED)
			for (const char *knob : {"force", "hardness", "pos", "loss"})
				if (ModuleControls::view(knob, p.geom, p.exciter, true).heard)
					checks.push_back({p, knob, true});

		std::vector<std::future<double>> effects;
		for (const auto &c : checks)
			effects.push_back(std::async(std::launch::async, [&c] { return effect(c.played, c.knob); }));

		bool ok = true;
		int greyed = 0;
		double loudestGreyed = 0.0, softestHeard = 1e9;
		for (std::size_t i = 0; i < checks.size(); ++i)
		{
			const auto &c = checks[i];
			const double db = effects[i].get();
			const bool right = c.heard ? db >= JUST_AUDIBLE_DB : db < JUST_AUDIBLE_DB;
			if (c.heard)
				softestHeard = std::min(softestHeard, db);
			else
			{
				++greyed;
				loudestGreyed = std::max(loudestGreyed, db);
			}
			if (!right)
			{
				std::printf("    [FAIL] %s on %s (body %d): %.1f dB, %s\n", c.knob.c_str(), c.played.name, c.played.geom, db,
							c.heard ? "shown but not heard" : "greyed but heard");
				ok = false;
			}
		}
		std::printf("    [%s] %d greyed knobs, the loudest changes %.1f dB; %zu named knobs, the softest changes %.1f dB (heard from %.0f dB)\n",
					ok ? "ok" : "FAIL", greyed, loudestGreyed, checks.size() - greyed, softestHeard, JUST_AUDIBLE_DB);
		return ok;
	}
}
