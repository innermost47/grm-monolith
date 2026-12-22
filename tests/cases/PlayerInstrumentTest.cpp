// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/PlayerInstrumentTest.h"
#include <cstdio>
#include "core/ModuleInstrument.h"
#include "core/PlayerInstrument.h"
#include "core/ScreenKeys.h"
#include "models/DrumId.hpp"
#include "models/ExciterType.hpp"
#include "models/FluteId.hpp"
#include "models/JingleId.hpp"
#include "models/ModuleGeom.hpp"
#include "models/StringSet.hpp"

namespace grmtest
{
	bool PlayerInstrumentTest::run()
	{
		using namespace instrument;
		using ui::HeldInstrument;
		bool ok = true;
		const auto expect = [&ok](bool passed, const char *what)
		{
			std::printf("    [%s] %s\n", passed ? "ok" : "FAIL", what);
			ok &= passed;
		};
		const auto holds = [](int geom, int exciter, int choice, HeldInstrument wanted) { return PlayerInstrument::of(geom, exciter, choice) == wanted; };
		expect(holds(GEOM_STRING, ExciterPluck, Sitar, HeldInstrument::Lute) && holds(GEOM_STRING, ExciterBow, 0, HeldInstrument::Fiddle) && holds(GEOM_STRING, ExciterPluck, Guzheng, HeldInstrument::Zither), "strings: a lute, a fiddle, a zither");
		expect(holds(GEOM_MEMBRANE, ExciterStrike, DrumTabla, HeldInstrument::Drum) && holds(GEOM_MEMBRANE, ExciterStrike, DrumDaf, HeldInstrument::FrameDrum), "heads: a drum, a frame drum");
		expect(holds(GEOM_CLOSED_TUBE, ExciterLips, 0, HeldInstrument::LongTube) && holds(GEOM_OPEN_TUBE, ExciterBlow, FluteBansuri, HeldInstrument::SideFlute) && holds(GEOM_OPEN_TUBE, ExciterBlow, FluteNey, HeldInstrument::EndFlute), "tubes: a didgeridoo, a side flute, an end flute");
		expect(holds(GEOM_BELL, ExciterShake, JingleSleighBells, HeldInstrument::Shaker) && holds(GEOM_BELL, ExciterStrike, JingleNone, HeldInstrument::Bell), "bells: shaken, or struck");
		expect(holds(GEOM_VOCAL_TRACT, ExciterVoice, 0, HeldInstrument::Nothing) && holds(GEOM_OFF, ExciterPluck, 0, HeldInstrument::Nothing), "a singer holds nothing");
		expect(ModuleInstrument::suffix(GEOM_STRING, ExciterPluck, true) == "string_set" && ModuleInstrument::suffix(GEOM_STRING, ExciterPluck, false).empty() && ModuleInstrument::suffix(GEOM_OFF, ExciterPluck, true).empty(), "the instrument menu is that of the body");

		ScreenKeys keys;
		juce::MidiBuffer midi;
		keys.play(60, 0.8f);
		keys.play(60, 0.0f);
		keys.drain(midi);
		int on = 0, off = 0;
		for (const auto event : midi)
		{
			on += event.getMessage().isNoteOn() && event.getMessage().getNoteNumber() == 60;
			off += event.getMessage().isNoteOff();
		}
		midi.clear();
		keys.drain(midi);
		expect(on == 1 && off == 1 && midi.isEmpty(), "a key of the screen reaches the block once");
		for (int i = 0; i < 1000; ++i)
			keys.play(i % 128, 0.5f);
		keys.drain(midi);
		expect(midi.getNumEvents() <= 128, "a window that plays too much never blocks the sound");
		return ok;
	}
}
