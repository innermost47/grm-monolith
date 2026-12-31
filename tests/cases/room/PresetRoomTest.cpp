// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/room/PresetRoomTest.h"
#include <cstdio>
#include "models/RenderScenario.hpp"
#include "support/measure/BandEnergy.h"
#include "support/render/OfflineRenderer.h"
#include "support/render/PresetSound.h"

namespace grmtest
{
	namespace
	{
		constexpr const char *MELODIC[] = {"Alto Recorder", "Bansuri", "Children Choir", "Clarinet", "Concert Flute", "Dizi", "Duduk", "Electric Sitar", "Guzheng", "Kargyraa",
			"Man Singer", "Mongolian Throat", "Native American Flute", "Ney", "Oboe", "Pan Flute", "Quena", "Sarod", "Shakuhachi", "Sitar",
			"Voice Organ", "Woman Singer", "Xiao"};
		constexpr double RELEASE = 1.0;		   // s
		// Under the leap of a shakuhachi: its octave would ask the room about another note, and one key from the next its tail goes from -5 to -17 dB.
		constexpr float STRUCK = 0.6f;
		constexpr double SMALLEST_TAIL = -15.0; // dB, half a second after the release, against the note
		constexpr double QUIETEST_NOTE = -20.0;	   // dB, the energy of a held note: two silences must not pass for a tail
	}

	bool PresetRoomTest::run()
	{
		bool pass = true;
		for (const char *name : MELODIC)
		{
			RenderScenario s;
			s.durationSeconds = 2.0;
			s.parameterOverrides = PresetSound::load(name);
			s.events = {ScenarioEvent::noteOn(0, 57, STRUCK), ScenarioEvent::noteOff(RELEASE, 57)};
			const auto out = OfflineRenderer().render(s);
			const auto level = [&](double from, double to)
			{ return BandEnergy::totalDb(out, static_cast<std::size_t>(from * s.sampleRate), static_cast<std::size_t>(to * s.sampleRate)); };
			// Half as long a stretch holds half the energy.
			const double held = level(0.5, 1.0), tail = level(1.5, 1.75) - held + 3.0;
			std::printf("  %-22s held %.1f dB, tail %.1f dB\n", name, held, tail);
			pass &= !s.parameterOverrides.empty() && held > QUIETEST_NOTE && tail > SMALLEST_TAIL;
		}
		return pass;
	}
}
