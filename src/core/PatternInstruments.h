// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <optional>
#include "models/Lineup.hpp"
#include "models/ModuleInstruments.hpp"
#include "models/SceneSound.hpp"
#include "models/Settings.hpp"

namespace instrument
{
	// The instruments of a scene, one for all the patterns of a track or several. Choosing one is for the pattern that is shown; a knob
	// that turns is for every pattern that has this instrument. A blank pattern takes the one of the pattern its track comes from.
	// It works on a sound held apart: SceneSounds has them all, SceneSoundSync writes the one that is shown into the knobs.
	class PatternInstruments
	{
	public:
		using Written = std::array<std::uint8_t, NUM_MODULES>; // one bit a pattern: something is written there

		static ModulePart take(const SceneSound &sound, int module); // the one that is shown
		static std::optional<ModulePart> find(const SceneSound &sound, int module, int number);
		static void put(SceneSound &sound, int module, const ModulePart &part);
		static void put(Settings &settings, int module, const ModulePart &part);

		// These ones come into the sound's own values.
		static void show(SceneSound &sound, const Lineup &lineup);
		static Lineup shown(const SceneSound &sound);
		// One knob (InstrumentKnobs) of an instrument that may not be shown.
		static void turn(SceneSound &sound, int module, int number, std::size_t place, float value);
		static bool isPlain(const SceneSound &sound); // every module has one instrument
		static juce::String nameOf(const ModulePart &part); // the one it was given, or that of its body and what excites it; empty: it is off

		// `now` is `before` after another instrument was chosen for this pattern: those that share its former one keep it.
		static void choose(SceneSound &now, const SceneSound &before, int module, int pattern, unsigned written);
		// A pattern comes with its instrument. `alike`: the number to share if it still is that instrument.
		static void bring(SceneSound &sound, int module, int pattern, const ModulePart &part, unsigned written, int alike = -1);
		static void spread(SceneSound &sound, int module, int pattern); // its instrument, for every pattern
		// The one that is shown, for every pattern of every module: a whole sound was chosen, where these ones are shown.
		static void gather(SceneSound &sound, const Written &shown);
		// Those that `like` has, and nothing else of it.
		static void restore(SceneSound &sound, const SceneSound &like, int module);

		// The same sound, told the same way whatever pattern is looked at: only the instruments that a pattern needs, in their order.
		static SceneSound told(SceneSound sound, const Written &written);

	private:
		static bool needs(const ModuleInstruments &all, int number, unsigned written, int except);
		static int freeNumber(const ModuleInstruments &all, unsigned written, int except);
		static void show(SceneSound &sound, int module, int number);
		static void sweep(ModuleInstruments &all); // those no pattern has any more
	};
}
