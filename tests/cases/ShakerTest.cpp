// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/ShakerTest.h"
#include <cmath>
#include <cstdio>
#include "models/ExciterType.hpp"
#include "models/MaterialId.hpp"
#include "models/ModuleGeom.hpp"
#include "models/RenderScenario.hpp"
#include "support/BandEnergy.h"
#include "support/OfflineRenderer.h"
#include "support/RoomFinishOverrides.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		constexpr double HISS_HZ = 8000.0;
		constexpr double MAX_HISS_SHARE_DB = -20.0;
		constexpr double MIN_RMS_DB = -55.0; // still clearly heard (it was -48 dBFS before smoothing the contacts)
	}

	bool ShakerTest::run()
	{
		// A small wooden shell full of grains, shaken for a second.
		RenderScenario s;
		s.durationSeconds = 1.2;
		s.parameterOverrides = {{"m1_geom", static_cast<float>(GEOM_PLATE)}, {"m1_material", static_cast<float>(MATERIAL_SPRUCE)},
								{"m1_keytrack", 0.0f}, {"m1_size", 0.08f}, {"m1_thickness", 0.003f}, {"m1_shape", 0.3f},
								{"m1_loss", 0.02f}, {"m1_exciter", static_cast<float>(ExciterShake)}, {"m1_hardness", 0.5f},
								{"m1_out_mix", 1.0f}, {"m2_geom", 0.0f}, {"coup_room", 2.0f}};
		RoomFinishOverrides::appendDeadest(s.parameterOverrides); // the smallest, deadest room: the shaker alone
		s.events = {ScenarioEvent::noteOn(0.0, 60, 1.0f), ScenarioEvent::noteOff(1.0, 60)};
		const auto out = OfflineRenderer().render(s);

		const double total = BandEnergy::totalDb(out);
		const double hiss = BandEnergy::db(out, DEFAULT_SAMPLE_RATE, BandEnergy::Band::Above, HISS_HZ) - total;
		const double rms = total - 10.0 * std::log10(static_cast<double>(out.size()));
		const bool quiet = hiss < MAX_HISS_SHARE_DB;
		const bool heard = rms > MIN_RMS_DB;
		std::printf("    [%s] hiss above %.0f Hz: %+.1f dB of the whole shaker (need < %+.0f)\n", quiet ? "ok" : "FAIL", HISS_HZ, hiss, MAX_HISS_SHARE_DB);
		std::printf("    [%s] shaker level %+.1f dBFS rms (need > %+.0f)\n", heard ? "ok" : "FAIL", rms, MIN_RMS_DB);
		return quiet && heard;
	}
}
