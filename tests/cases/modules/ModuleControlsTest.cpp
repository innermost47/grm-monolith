// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/modules/ModuleControlsTest.h"
#include <cstdio>
#include <string>
#include "core/modules/ModuleControls.h"
#include "core/modules/ParameterRegistry.h"
#include "models/window/ChoiceIconSet.hpp"
#include "models/bodies/ExciterType.hpp"
#include "models/gestures/LfoTarget.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "support/stage/IconFiles.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		struct Expected
		{
			int exciter;
			const char *force;
			const char *hardness;
			const char *point;
		};
		constexpr Expected EXPECTED[] = {{ExciterStrike, "Force", "Hardness", "Strike Point"},
										 {ExciterPluck, "Force", "Hardness", "Pluck Point"},
										 {ExciterBow, "Pressure", "Bow Speed", "Bow Point"},
										 {ExciterBlow, "Breath", "Overblow", "Drive Point"},
										 {ExciterReed, "Breath", "Embouchure", "Drive Point"},
										 {ExciterVoice, "Breath", "Pressed", "Drive Point"},
										 {ExciterShake, "Shake", "Grains", "Hit Point"},
										 {ExciterLips, "Breath", "Lip Tension", "Drive Point"}};

		const ParamDef *definition(const std::string &id)
		{
			for (const auto &d : ParameterRegistry::definitions())
				if (d.id == id)
					return &d;
			return nullptr;
		}
	}

	bool ModuleControlsTest::run()
	{
		bool ok = true;
		const std::string prefix = ParameterRegistry::modulePrefix(0);

		// The exciter names its knobs.
		for (const auto &e : EXPECTED)
		{
			const auto force = ModuleControls::view("force", {GEOM_STRING, e.exciter, true}).label;
			const auto hardness = ModuleControls::view("hardness", {GEOM_STRING, e.exciter, true}).label;
			const auto point = ModuleControls::view("pos", {GEOM_STRING, e.exciter, true}).label;
			const auto profile = ModuleControls::view("shape", {GEOM_STRING, e.exciter, true});
			if (profile.heard != (e.exciter == ExciterStrike) || (profile.heard && profile.label != "Piano") ||
				ModuleControls::view("shape", {GEOM_STRING, e.exciter, false}).heard)
				return false;
			if (force != e.force || hardness != e.hardness || point != e.point)
			{
				std::printf("    exciter %d: knobs named %s / %s / %s, expected %s / %s / %s\n", e.exciter, force.c_str(), hardness.c_str(),
							point.c_str(), e.force, e.hardness, e.point);
				ok = false;
			}
		}

		// An LFO target carries its knob's name, for the host as for the card.
		const auto *targets = definition(prefix + "lfo_target");
		for (int t = LfoNone + 1; targets != nullptr && t < LFO_TARGET_COUNT; ++t)
		{
			const auto *knob = definition(prefix + ParameterRegistry::lfoTargetSuffix(t));
			if (knob == nullptr || targets->choices[static_cast<size_t>(t)] != knob->name)
			{
				std::printf("    LFO target %d is named '%s', its knob '%s'\n", t, targets->choices[static_cast<size_t>(t)].c_str(),
							knob != nullptr ? knob->name.c_str() : "?");
				ok = false;
			}
		}

		// A module without a body is silent.
		for (int exciter = 0; exciter < EXCITER_TYPE_COUNT; ++exciter)
			for (int t = LfoNone + 1; t < LFO_TARGET_COUNT; ++t)
			{
				const auto view = ModuleControls::view(ParameterRegistry::lfoTargetSuffix(t), {GEOM_OFF, exciter, true});
				if (view.heard)
				{
					std::printf("    %s is heard on a module without a body\n", view.label.c_str());
					ok = false;
				}
			}

		// Only an overtone voice on the vocal tract focuses a harmonic.
		for (int geom = GEOM_OFF; geom < GEOM_COUNT; ++geom)
			for (int exciter = 0; exciter < EXCITER_TYPE_COUNT; ++exciter)
				for (int style = 0; style < vocal::StyleCount; ++style)
				{
					const auto view = ModuleControls::view(vocal::HARMONIC_ID, {geom, exciter, true, style});
					const bool expected = geom == GEOM_VOCAL_TRACT && exciter == ExciterVoice && style == vocal::Overtone;
					if (view.heard != expected || view.label != vocal::HARMONIC_NAME)
					{
						std::printf("    Harmonic on body %d, exciter %d, style %d: heard %d, expected %d\n", geom, exciter, style,
									view.heard, expected);
						ok = false;
					}
				}

		// Every meaning a target can take, on every body and exciter, has its icon (the plugin preloads them all).
		const auto &meanings = ModuleControls::targetMeanings();
		for (const auto &meaning : meanings)
		{
			const auto icon = ui::targetIcon(meaning);
			if (!IconFiles::isDrawable(icon))
			{
				std::printf("    %s: missing or not a drawable 256-unit SVG\n", icon.c_str());
				ok = false;
			}
		}

		std::printf("    %zu exciters name their knobs, %d LFO targets named as their knobs, %zu target icons drawable\n",
					std::size(EXPECTED), LFO_TARGET_COUNT - 1, meanings.size());
		return ok;
	}
}
