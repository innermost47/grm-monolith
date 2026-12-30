// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/room/RoomMaterialsTest.h"
#include <cmath>
#include <cstdio>
#include "core/engine/CoreConstants.hpp"
#include "core/modules/ParameterRegistry.h"
#include "core/room/absorption/RoomAbsorption.h"
#include "core/room/RoomAcoustics.h"
#include "core/room/RoomGeometry.h"
#include "core/room/absorption/SurfaceMaterialLibrary.h"

namespace grmtest
{
	namespace
	{
		using instrument::SurfaceMaterialLibrary;

		constexpr double HAND_TOLERANCE = 1e-12;
		constexpr double HAND_ROOM_WIDTH = 8.0; // 8 x 6 x 2.8 m: walls 78.4 m2, floor and ceiling 48 m2 each
		constexpr double HAND_FURNISHED_SHARE = 0.3;
		// Plasterboard walls, wooden floor, plaster ceiling, 30 % of the floor in upholstered seats, at 1 kHz (the
		// published coefficients 0.04, 0.09, 0.03 and 0.89): (78.4 * 0.04 + 48 * 0.09 + 48 * 0.03 + 14.4 * (0.89 - 0.09))
		// / 174.4.
		constexpr double HAND_MEAN_AT_1K = (78.4 * 0.04 + 48.0 * 0.09 + 48.0 * 0.03 + 14.4 * (0.89 - 0.09)) / 174.4;
		constexpr int BAND_1K = 5;

		bool checkCoefficients()
		{
			bool ok = true;
			for (int id = 0; id < instrument::SURFACE_MATERIAL_COUNT; ++id)
			{
				const auto &m = SurfaceMaterialLibrary::get(id);
				bool inRange = m.measuredBands >= 1 && m.measuredBands <= instrument::SURFACE_TABLE_BANDS;
				for (int b = 0; inRange && b < m.measuredBands; ++b)
					inRange = m.alpha[b] >= instrument::ROOM_ABSORPTION_MIN && m.alpha[b] <= instrument::ROOM_ABSORPTION_MAX;
				if (!inRange)
					std::printf("    [FAIL] %s: a measured coefficient outside [%.2f, %.2f]\n", m.name, instrument::ROOM_ABSORPTION_MIN, instrument::ROOM_ABSORPTION_MAX);
				ok &= inRange;
			}
			std::printf("    [%s] every measured coefficient within [%.2f, %.2f] (the network's memory is sized for the minimum)\n",
						ok ? "ok" : "FAIL", instrument::ROOM_ABSORPTION_MIN, instrument::ROOM_ABSORPTION_MAX);
			return ok;
		}

		bool checkChoices()
		{
			bool ok = true;
			for (int s = 0; s < instrument::ROOM_SURFACE_COUNT; ++s)
			{
				const auto surface = static_cast<instrument::RoomSurface>(s);
				const int count = SurfaceMaterialLibrary::choiceCount(surface);
				ok &= SurfaceMaterialLibrary::defaultChoice(surface) >= 0 && SurfaceMaterialLibrary::defaultChoice(surface) < count;
				ok &= static_cast<int>(SurfaceMaterialLibrary::names(surface).size()) == count;
				for (int c = 0; c < count; ++c)
					ok &= SurfaceMaterialLibrary::choiceOf(surface, SurfaceMaterialLibrary::materialOf(surface, c)) == c;
			}
			std::printf("    [%s] each surface: default within its choices, choice <-> material both ways\n", ok ? "ok" : "FAIL");
			return ok;
		}

		bool checkHeldBands()
		{
			// A material measured to 8 kHz (carpet) and one measured to 4 kHz (fissured ceiling tile).
			instrument::BandAbsorption full, short4k;
			SurfaceMaterialLibrary::bandAbsorption(instrument::SURFACE_CARPET, full);
			SurfaceMaterialLibrary::bandAbsorption(instrument::SURFACE_ACOUSTIC_TILES, short4k);
			const bool ok = full[0] == 0.08 && full[1] == 0.08 && full[2] == 0.08 && full[5] == 0.60 && full[8] == 0.80 &&
							full[9] == 0.80 && short4k[7] == 0.99 && short4k[8] == 0.99 && short4k[9] == 0.99;
			std::printf("    [%s] published bands in place, the nearest measured one held below 125 Hz and above the last\n", ok ? "ok" : "FAIL");
			return ok;
		}

		instrument::RoomFinish handFinish(double furnishedShare)
		{
			instrument::RoomFinish finish;
			finish.material[instrument::ROOM_SURFACE_WALLS] = instrument::SURFACE_PLASTERBOARD;
			finish.material[instrument::ROOM_SURFACE_FLOOR] = instrument::SURFACE_WOOD_FLOOR;
			finish.material[instrument::ROOM_SURFACE_CEILING] = instrument::SURFACE_HARD_PLASTER;
			finish.furnishedShare = furnishedShare;
			return finish;
		}

		bool checkHandMean()
		{
			const instrument::RoomGeometry geometry(HAND_ROOM_WIDTH);
			instrument::BandAbsorption mean;
			instrument::RoomAbsorption::mean(geometry, handFinish(HAND_FURNISHED_SHARE), mean);
			const double error = std::abs(mean[BAND_1K] - HAND_MEAN_AT_1K);
			const bool ok = error < HAND_TOLERANCE;
			std::printf("    [%s] 8 m room, mean absorption at 1 kHz %.5f against %.5f by hand (error %.1e)\n", ok ? "ok" : "FAIL",
						mean[BAND_1K], HAND_MEAN_AT_1K, error);
			return ok;
		}

		bool checkFurnishing()
		{
			const instrument::RoomGeometry geometry(HAND_ROOM_WIDTH);
			instrument::BandAbsorption bare, furnished;
			instrument::RoomAbsorption::mean(geometry, handFinish(instrument::ROOM_FURNISHING_MIN), bare);
			instrument::RoomAbsorption::mean(geometry, handFinish(instrument::ROOM_FURNISHING_MAX), furnished);
			const instrument::RoomAcoustics bareRoom(geometry, bare), furnishedRoom(geometry, furnished);
			bool ok = true;
			for (double f : instrument::ROOM_BAND_CENTRES_HZ)
				ok &= furnishedRoom.reverbTime(f) < bareRoom.reverbTime(f);
			std::printf("    [%s] furnishing shortens the reverberation in every band (1 kHz: %.2f s bare, %.2f s furnished)\n",
						ok ? "ok" : "FAIL", bareRoom.reverbTime(1000.0), furnishedRoom.reverbTime(1000.0));
			return ok;
		}

		void printDefaultRoom()
		{
			const auto settings = instrument::ParameterRegistry::defaults();
			const instrument::RoomGeometry geometry(settings["coup_room"]);
			instrument::RoomFinish finish;
			for (int s = 0; s < instrument::ROOM_SURFACE_COUNT; ++s)
			{
				const auto surface = static_cast<instrument::RoomSurface>(s);
				finish.material[s] = SurfaceMaterialLibrary::materialOf(surface, static_cast<int>(std::lround(settings[instrument::ParameterRegistry::roomSurfaceId(surface)])));
			}
			finish.furnishedShare = settings["coup_furnish"];
			instrument::BandAbsorption mean;
			instrument::RoomAbsorption::mean(geometry, finish, mean);
			const instrument::RoomAcoustics acoustics(geometry, mean);
			std::printf("    default room (%.0f m, %s / %s / %s, furnished %.0f %%): RT60", settings["coup_room"],
						SurfaceMaterialLibrary::get(finish.material[0]).name, SurfaceMaterialLibrary::get(finish.material[1]).name,
						SurfaceMaterialLibrary::get(finish.material[2]).name, 100.0 * finish.furnishedShare);
			for (double f : instrument::ROOM_BAND_CENTRES_HZ)
				std::printf(" %.0f Hz %.2f s,", f, acoustics.reverbTime(f));
			std::printf(" critical distance %.2f m\n", acoustics.criticalDistance(1000.0));
		}
	}

	bool RoomMaterialsTest::run()
	{
		bool ok = checkCoefficients();
		ok &= checkChoices();
		ok &= checkHeldBands();
		ok &= checkHandMean();
		ok &= checkFurnishing();
		printDefaultRoom();
		return ok;
	}
}
