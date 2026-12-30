// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/drums/KickImpactTest.h"
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
#include "core/engine/CoreConstants.hpp"
#include "models/bodies/MaterialId.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "models/RenderScenario.hpp"
#include "support/measure/BandEnergy.h"
#include "support/render/OfflineRenderer.h"
#include "support/reference/RoomFinishOverrides.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		constexpr double CLICK_HZ = 1500.0;
		constexpr double ATTACK_SECONDS = 0.03;
		constexpr double MIN_CLICK_SHARE_DB = -30.0; // attack energy above CLICK_HZ against all of the attack
		constexpr double MIN_HARDNESS_GAIN_DB = 6.0;
		constexpr double DAMPED_TAIL_FROM = 0.25, DAMPED_TAIL_TO = 0.5;
		constexpr double MAX_DAMPED_TAIL_DB = -40.0; // tail energy against the attack, Loss at maximum

		// A 22 in kick: Mylar 10 mil head near 55 Hz (tension from T = sigma (pi f D / j01)^2).
		RenderScenario kick(float hardness, float loss)
		{
			RenderScenario s;
			s.durationSeconds = 0.6;
			s.parameterOverrides = {{"m1_geom", static_cast<float>(GEOM_MEMBRANE)}, {"m1_material", static_cast<float>(MATERIAL_MYLAR)},
									{"m1_keytrack", 0.0f}, {"m1_size", 0.56f}, {"m1_thickness", 0.000254f}, {"m1_tension", 569.0f},
									{"m1_pos", 0.1f}, {"m1_pickup", 0.3f}, {"m1_loss", loss}, {"m1_hardness", hardness},
									{"m1_out_mix", 1.0f}, {"m2_geom", 0.0f}, {"coup_room", 2.0f}};
			RoomFinishOverrides::appendDeadest(s.parameterOverrides); // the smallest, deadest room: the head alone
			s.events = {ScenarioEvent::noteOn(0.0, 36, 1.0f)};
			return s;
		}
	}

	bool KickImpactTest::run()
	{
		OfflineRenderer renderer;
		const auto attackEnd = static_cast<std::size_t>(ATTACK_SECONDS * DEFAULT_SAMPLE_RATE);
		auto clickShare = [&](const std::vector<float> &out)
		{
			return BandEnergy::db(out, DEFAULT_SAMPLE_RATE, BandEnergy::Band::Above, CLICK_HZ, 0, attackEnd) - BandEnergy::totalDb(out, 0, attackEnd);
		};

		const double hard = clickShare(renderer.render(kick(0.95f, 0.02f)));
		const double soft = clickShare(renderer.render(kick(0.1f, 0.02f)));
		const bool clicks = hard > MIN_CLICK_SHARE_DB;
		const bool harder = hard - soft > MIN_HARDNESS_GAIN_DB;
		std::printf("    [%s] hard beater: %+.1f dB of the attack above %.0f Hz (need > %+.0f)\n", clicks ? "ok" : "FAIL", hard, CLICK_HZ, MIN_CLICK_SHARE_DB);
		std::printf("    [%s] hard beater clicks %+.1f dB more than a soft one (need > %+.0f)\n", harder ? "ok" : "FAIL", hard - soft, MIN_HARDNESS_GAIN_DB);

		const auto damped = renderer.render(kick(0.5f, static_cast<float>(PARAM_LOSS_MAX)));
		const auto from = static_cast<std::size_t>(DAMPED_TAIL_FROM * DEFAULT_SAMPLE_RATE), to = static_cast<std::size_t>(DAMPED_TAIL_TO * DEFAULT_SAMPLE_RATE);
		const double tail = BandEnergy::totalDb(damped, from, to) - BandEnergy::totalDb(damped, 0, attackEnd);
		const bool dies = tail < MAX_DAMPED_TAIL_DB;
		std::printf("    [%s] Loss at maximum: tail %.2f-%.2f s at %+.1f dB of the attack (need < %+.0f)\n", dies ? "ok" : "FAIL", DAMPED_TAIL_FROM, DAMPED_TAIL_TO, tail, MAX_DAMPED_TAIL_DB);
		return clicks && harder && dies;
	}
}
