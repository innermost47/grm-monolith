// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/PresetRoomTest.h"
#include <cstdio>
#include "models/RenderScenario.hpp"
#include "support/BandEnergy.h"
#include "support/OfflineRenderer.h"
#include "support/PresetSound.h"

namespace grmtest
{
	namespace
	{
		constexpr const char *MELODIC[] = {"Alto Recorder", "Bansuri", "Children Choir", "Concert Flute", "Dizi", "Guzheng", "Kargyraa",
			"Man Singer", "Mongolian Throat", "Native American Flute", "Ney", "Pan Flute", "Quena", "Sarod", "Shakuhachi", "Sitar",
			"Voice Organ", "Woman Singer", "Xiao"};
		constexpr double RELEASE = 1.0;		   // s
		constexpr double SMALLEST_TAIL = -15.0; // dB, half a second after the release, against the note
	}

	bool PresetRoomTest::run()
	{
		bool pass = true;
		for (const char *name : MELODIC)
		{
			RenderScenario s;
			s.durationSeconds = 2.0;
			s.parameterOverrides = PresetSound::load(name);
			s.events = {ScenarioEvent::noteOn(0, 57, 0.8f), ScenarioEvent::noteOff(RELEASE, 57)};
			const auto out = OfflineRenderer().render(s);
			const auto level = [&](double from, double to)
			{ return BandEnergy::totalDb(out, static_cast<std::size_t>(from * s.sampleRate), static_cast<std::size_t>(to * s.sampleRate)); };
			// Half as long a stretch holds half the energy.
			const double tail = level(1.5, 1.75) - level(0.5, 1.0) + 3.0;
			std::printf("  %-22s tail %.1f dB\n", name, tail);
			pass &= !s.parameterOverrides.empty() && tail > SMALLEST_TAIL;
		}
		return pass;
	}
}
