// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/midi/KeyMeaning.hpp"
#include <string>
#include "core/gestures/KnobWriter.h"
#include "models/dice/Assembly.hpp"
#include "models/drums/DrumPad.hpp"

namespace instrument
{
	// Turns a module into the instrument picked in a menu: the strings and the body, the drum, the set of bells, the flute, the reed or the
	// singer it names, and the knobs that build it. Every knob still turns afterwards.
	class InstrumentBuilder
	{
	public:
		// `suffix`: the parameter that names the instrument (ModuleInstrument::suffix, or the singer).
		static void choose(const KnobWriter &knobs, const std::string &suffix, int choice);
		static void assemble(const KnobWriter &knobs, const Assembly &parts);
		// The keys of a head are its strokes, or notes. What each pad was given stays.
		static void strike(const KnobWriter &knobs, bool strokes);
		static void keys(const KnobWriter &knobs, KeyMeaning meaning);
		static void pads(const KnobWriter &knobs); // of a drum, each as it was built
		static void pad(const KnobWriter &knobs, int index, const DrumPad &pad);

	private:
		static void drum(const KnobWriter &knobs, int id);
		static void bells(const KnobWriter &knobs, int id);
		static void flute(const KnobWriter &knobs, int id);
		static void reed(const KnobWriter &knobs, int id);
		static void breath(const KnobWriter &knobs); // of a player who begins: nothing but the note
		static void strings(const KnobWriter &knobs, int set);
		static void name(const KnobWriter &knobs);
		static void table(const KnobWriter &knobs, int wood);
		static void bridge(const KnobWriter &knobs, int carrier);
		static void restring(const KnobWriter &knobs, int matter);
		static void body(const KnobWriter &knobs, int kind);
	};
}
