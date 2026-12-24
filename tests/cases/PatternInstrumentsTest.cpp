// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/PatternInstrumentsTest.h"
#include <algorithm>
#include <cstdio>
#include <memory>
#include "core/InstrumentKnobs.h"
#include "core/ParameterRegistry.h"
#include "core/PatternInstruments.h"
#include "models/ModuleGeom.hpp"
#include "models/SequencerData.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		using Set = PatternInstruments;

		bool check(bool ok, const char *what)
		{
			std::printf("    [%s] %s\n", ok ? "ok" : "FAIL", what);
			return ok;
		}

		std::size_t place(const std::string &id)
		{
			const auto &defs = ParameterRegistry::definitions();
			return static_cast<std::size_t>(std::find_if(defs.begin(), defs.end(), [&id](const auto &def) { return def.id == id; }) - defs.begin());
		}

		SceneSound plain()
		{
			SceneSound sound;
			for (const auto &def : ParameterRegistry::definitions())
				sound.values.push_back(def.defaultValue);
			sound.rests = sound.values;
			sound.preset = "One";
			return sound;
		}

		// Another body for the first module, as a hand picks it with this pattern in sight.
		SceneSound pick(SceneSound sound, int pattern, int body, unsigned written)
		{
			auto lineup = Set::shown(sound);
			lineup.of[0] = static_cast<std::uint8_t>(sound.instruments[0].number(pattern));
			Set::show(sound, lineup);
			auto after = sound;
			after.values[place("m1_geom")] = static_cast<float>(body);
			Set::choose(after, sound, 0, pattern, written);
			return after;
		}

		int bodyOf(const SceneSound &sound, int pattern)
		{
			const auto part = Set::find(sound, 0, sound.instruments[0].number(pattern));
			auto whole = sound;
			if (part)
				Set::put(whole, 0, *part);
			return part ? static_cast<int>(whole.values[place("m1_geom")]) : -1;
		}

		bool knobs()
		{
			const auto &defs = ParameterRegistry::definitions();
			bool aligned = true;
			for (int m = 0; m < NUM_MODULES; ++m)
			{
				aligned &= InstrumentKnobs::of(m).size() == InstrumentKnobs::suffixes().size();
				for (std::size_t i = 0; aligned && i < InstrumentKnobs::of(m).size(); ++i)
					aligned &= defs[InstrumentKnobs::of(m)[i]].id == ParameterRegistry::modulePrefix(m) + InstrumentKnobs::suffixes()[i];
			}
			bool ok = check(aligned, "the knobs of an instrument are the same ones, in the same order, in every module");
			ok &= check(InstrumentKnobs::moduleOf(place("m3_tension")) == 2 && InstrumentKnobs::moduleOf(place("m3_pan")) == -1 && InstrumentKnobs::moduleOf(place("m3_out_mix")) == -1,
						"a string's tension belongs to the instrument, its place and its fader to the module");
			auto sound = plain();
			const auto before = sound.values;
			sound.values[place("m2_tension")] += 5.0f;
			const bool turned = InstrumentKnobs::picked(before, sound.values) == 0;
			sound.values[place("m2_exciter")] += 1.0f;
			sound.values[place("m4_drum")] += 1.0f;
			return check(turned && InstrumentKnobs::picked(before, sound.values) == 0b1010u, "a knob turned leaves the instrument, a choice in a list makes another one") && ok;
		}

		bool choices()
		{
			const auto start = pick(plain(), 0, GEOM_STRING, 1);
			bool ok = check(Set::isPlain(start) && bodyOf(start, 0) == GEOM_STRING, "alone, a pattern changes the instrument there is");
			auto sound = pick(start, 1, GEOM_BELL, 1);
			ok &= check(bodyOf(sound, 0) == GEOM_STRING && bodyOf(sound, 1) == GEOM_BELL && !Set::isPlain(sound), "the second one gets its own, the first keeps its strings");
			sound = pick(sound, 1, GEOM_PLATE, 1);
			ok &= check(bodyOf(sound, 1) == GEOM_PLATE && sound.instruments[0].others.size() == 1, "chosen again, it takes the place of the last one");
			sound = pick(sound, 0, GEOM_BAR, 1);
			ok &= check(bodyOf(sound, 0) == GEOM_BAR && bodyOf(sound, 1) == GEOM_PLATE && sound.instruments[0].others.size() == 1, "in the first one too");

			unsigned written = 0;
			auto all = plain();
			for (int p = 0; p < SEQ_PATTERNS; ++p)
			{
				all = pick(all, p, GEOM_STRING + p, written |= 1u << p);
			}
			bool each = all.instruments[0].others.size() == SEQ_PATTERNS - 1;
			for (int p = 0; p < SEQ_PATTERNS; ++p)
				each &= bodyOf(all, p) == GEOM_STRING + p;
			ok &= check(each, "eight patterns have eight instruments");

			// A knob of one that is not shown.
			const int number = all.instruments[0].number(2);
			const auto shown = all.values;
			Set::turn(all, 0, number, place("m1_tension"), 77.0f);
			const auto part = Set::find(all, 0, number);
			auto whole = all;
			Set::put(whole, 0, *part);
			ok &= check(all.values == shown && whole.values[place("m1_tension")] == 77.0f && bodyOf(all, 2) == GEOM_STRING + 2, "a knob is turned on one that is not in sight, the one that is stays as it is");

			auto back = all;
			Set::restore(back, start, 0);
			return check(Set::isPlain(back) && back.values == start.values, "given back what it had, all of it is there") && ok;
		}

		bool patterns()
		{
			auto sound = pick(pick(plain(), 0, GEOM_STRING, 1), 1, GEOM_BELL, 0b11);
			const auto bell = *Set::find(sound, 0, sound.instruments[0].number(1));
			Set::bring(sound, 0, 5, bell, 0b11);
			bool ok = check(sound.instruments[0].number(5) == sound.instruments[0].number(1) && sound.instruments[0].others.size() == 1, "a pattern pasted shares the instrument it came with");
			auto other = plain();
			Set::bring(other, 0, 3, bell, 0b1);
			ok &= check(bodyOf(other, 3) == GEOM_BELL && bodyOf(other, 0) != GEOM_BELL, "in another scene, it brings it");

			// Which pattern is looked at says nothing of the sound.
			auto turned = sound;
			Lineup lineup = Set::shown(turned);
			lineup.of[0] = static_cast<std::uint8_t>(turned.instruments[0].number(0));
			Set::show(turned, lineup);
			ok &= check(!(turned == sound) && Set::told(turned, {0b11}) == Set::told(sound, {0b11}), "told, it is the same sound whatever pattern is in sight");
			auto blank = sound;
			blank.instruments[0].of[7] = blank.instruments[0].of[1];
			ok &= check(Set::told(blank, {0b11}) == Set::told(sound, {0b11}), "nor what a blank pattern was lent");

			Set::spread(sound, 0, 1);
			ok &= check(Set::isPlain(sound) && bodyOf(sound, 0) == GEOM_BELL && bodyOf(sound, 6) == GEOM_BELL, "the instrument of one is given to all");
			return ok;
		}

		bool scenes()
		{
			auto data = std::make_unique<SequencerData>();
			auto &sounds = data->sounds;
			for (int scene : {0, 1})
				for (int p : {0, 1})
					data->steps({scene, 0, p})[0].gate.store(true);
			const auto both = pick(pick(plain(), 0, GEOM_STRING, 1), 1, GEOM_BELL, 0b11);
			sounds.place(0, both);
			sounds.place(1, both);
			bool ok = check(sounds.instrumentOf({0, 0, 0}) == both.instruments[0].number(0) && sounds.instrumentOf({0, 0, 1}) == both.instruments[0].number(1) && sounds.instrumentOf({0, 0, 0}) != sounds.instrumentOf({0, 0, 1}),
							"the audio thread reads which instrument a pattern has");
			const auto version = sounds.version(0);
			auto turned = both;
			Lineup first = Set::shown(both);
			first.of[0] = static_cast<std::uint8_t>(both.instruments[0].number(0));
			Set::show(turned, first);
			sounds.set(0, turned);
			ok &= check(sounds.version(0) == version, "to look at another pattern is not to change the sound");

			turned.values[place("m1_tension")] = 91.0f;
			sounds.set(0, turned);
			const auto linked = *sounds.get(1);
			const auto strings = *Set::find(linked, 0, linked.instruments[0].number(0)), bell = *Set::find(linked, 0, linked.instruments[0].number(1));
			auto whole = linked, rung = linked;
			Set::put(whole, 0, strings);
			Set::put(rung, 0, bell);
			ok &= check(sounds.version(0) != version && whole.values[place("m1_tension")] == 91.0f && rung.values[place("m1_tension")] != 91.0f, "a knob turned is turned in the other scene of the template, on the same instrument alone");
			sounds.place(0, pick(turned, 0, GEOM_PLATE, 0b11));
			ok &= check(bodyOf(*sounds.get(0), 0) == GEOM_PLATE && bodyOf(*sounds.get(1), 0) == GEOM_STRING, "an instrument chosen in one is not chosen in the other");

			Settings settings;
			Lineup second = Set::shown(*sounds.get(1));
			second.of[0] = static_cast<std::uint8_t>(sounds.instrumentOf({1, 0, 1}));
			sounds.settingsOf(1, second, settings);
			ok &= check(static_cast<int>(settings["m1_geom"]) == GEOM_BELL, "the solver reads the sound of a scene with the instrument of any of its patterns");

			auto copy = std::make_unique<SequencerData>();
			copy->fromXml(*data->toXml());
			bool same = true;
			for (int scene : {0, 1})
				same &= *copy->sounds.get(scene) == *sounds.get(scene);
			ok &= check(same, "the session gives all of them back");

			auto older = std::make_unique<SequencerData>();
			older->steps({0, 0, 0})[0].gate.store(true);
			older->sounds.place(0, plain());
			ok &= check(!older->toXml()->toString().contains("INSTRUMENT"), "with one instrument a track, it is written as it was before");
			return ok;
		}
	}

	bool PatternInstrumentsTest::run()
	{
		bool ok = knobs();
		ok &= choices();
		ok &= patterns();
		ok &= scenes();
		return ok;
	}
}
