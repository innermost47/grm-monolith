// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/piano/PianoWiresTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>
#include "core/bodies/BodyConstants.hpp"
#include "core/bodies/MaterialLibrary.h"
#include "core/modules/ModuleControls.h"
#include "core/modules/ParameterRegistry.h"
#include "core/piano/PianoLossSolver.h"
#include "core/piano/PianoScaleSolver.h"
#include "core/strings/bridge/StringBridgeConstants.hpp"
#include "core/strings/StringSetConstants.hpp"
#include "core/tuning/Tuning.h"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/MaterialId.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "models/strings/StringBridge.hpp"
#include "support/measure/BandEnergy.h"
#include "support/measure/OctaveProfile.h"
#include "support/render/OfflineRenderer.h"
#include "support/reference/PianoStrung.hpp"
#include "support/measure/PitchDetector.h"
#include "support/measure/SideBySide.hpp"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		using namespace grmtest::strung;

		std::vector<float> render(const Knobs &knobs, std::vector<ScenarioEvent> events, double seconds)
		{
			RenderScenario scenario;
			scenario.durationSeconds = seconds;
			scenario.parameterOverrides = knobs;
			scenario.events = std::move(events);
			return OfflineRenderer().render(scenario);
		}
		double decibels(double level) { return 20.0 * std::log10(level + 1e-15); }
		double loud(const std::vector<float> &out, double from, double to)
		{
			double sum = 0.0;
			const auto a = 2 * static_cast<std::size_t>(from * DEFAULT_SAMPLE_RATE), b = std::min(out.size(), 2 * static_cast<std::size_t>(to * DEFAULT_SAMPLE_RATE));
			for (std::size_t i = a; i < b; ++i)
				sum += static_cast<double>(out[i]) * out[i];
			return decibels(std::sqrt(sum / static_cast<double>(std::max<std::size_t>(1, b - a))));
		}
		double peak(const std::vector<float> &out)
		{
			float most = 0.0f;
			for (const float v : out)
				most = std::isfinite(v) ? std::max(most, std::abs(v)) : 1e9f;
			return decibels(most);
		}

		bool check(bool condition, const std::string &what)
		{
			std::printf("[%s] %s\n", condition ? "PASS" : "FAIL", what.c_str());
			return condition;
		}
		// How far from its key, in cents.
		double astray(const std::vector<float> &out, int key)
		{
			std::vector<double> heard;
			for (std::size_t i = 2 * static_cast<std::size_t>(0.2 * DEFAULT_SAMPLE_RATE); i < 2 * static_cast<std::size_t>(0.7 * DEFAULT_SAMPLE_RATE); i += 2)
				heard.push_back(out[i]);
			const double wanted = Tuning::noteFrequency(key);
			return 1200.0 * std::log2(PitchDetector::detect(heard, DEFAULT_SAMPLE_RATE, wanted) / wanted);
		}
		// How much of what sounds is above 3 kHz, dB.
		double bright(const std::vector<float> &out, double from, double to)
		{
			const auto a = static_cast<std::size_t>(from * DEFAULT_SAMPLE_RATE), b = static_cast<std::size_t>(to * DEFAULT_SAMPLE_RATE);
			return BandEnergy::db(out, DEFAULT_SAMPLE_RATE, BandEnergy::Band::Above, 3000.0, a, b) - BandEnergy::totalDb(out, a, b);
		}
		std::vector<float> key(const Knobs &knobs, int note, double seconds = 1.0, float force = 0.8f) { return render(knobs, {ScenarioEvent::noteOn(0.0, note, force)}, seconds); }

		// What was a piano before its strings had a name still is, to the bit, whatever body it kept without a sound.
		bool asBefore()
		{
			const auto unnamed = with(piano(), {{"m1_string_set", static_cast<float>(GenericStrings)}, {"m1_shape", 0.4f}, {"m1_material", static_cast<float>(MATERIAL_NYLON)}});
			const auto chord = [](const Knobs &knobs) { return render(knobs, {ScenarioEvent::noteOn(0.0, 40, 0.8f), ScenarioEvent::noteOn(0.1, 64, 0.5f), ScenarioEvent::noteOff(0.6, 40)}, 1.0); };
			const auto before = chord(unnamed);
			bool ok = check(before == chord(with(unnamed, onBody(BodySitar))), "a piano without a name does not hear the body it kept");
			ok &= check(before == chord(with(unnamed, {{"m1_string_set", static_cast<float>(PianoStrings)}})), "it is the same once its strings have their name");
			ok &= check(chord(piano()) == chord(with(piano(), {{std::string("m1_") + courses::MATTER_ID, 1.0f + MATERIAL_STEEL}})), "and in steel, which it is built of");
			return ok;
		}

		// The strings as measured on a piano, against their own losses and what the table of that piano takes.
		bool losses()
		{
			const auto &scale = PianoScaleSolver::reference();
			const auto &own = PianoLossSolver::of(MATERIAL_STEEL);
			bool ok = true;
			for (int k = 3; k < piano::KEY_COUNT; k += 12)
			{
				const auto &wire = scale[static_cast<std::size_t>(k)];
				const double support = piano::BRIDGE_MOBILITY * wire.tension / wire.length, measured = wire.response.decay + wire.response.quadraticDecay;
				const double alone = own[static_cast<std::size_t>(k)].rate(wire.firstHz);
				std::printf("    key %d, %6.1f Hz: measured %.2f a second; solved %.2f, of which %.2f its own\n", k + 1, wire.firstHz, measured, support + alone, alone);
				// Below, the table of a piano is stiffer than its mean, which the measured losses know.
				ok &= alone < measured && (k < 27 || std::abs(std::log2((support + alone) / measured)) < 1.0);
			}
			return check(ok, "what a string loses by itself, and what a table takes, are those of a piano");
		}

		struct Hand
		{
			const char *name;
			int exciter;
			float force;
		};
		constexpr Hand HANDS[]{{"hammer", ExciterStrike, 1.0f}, {"plectrum", ExciterPluck, 1.0f}, {"bow", ExciterBow, 6.0f}}; // a wire this heavy asks for a heavy bow

		bool everywhere()
		{
			bool ok = true;
			for (const Hand &hand : HANDS)
				for (int kind = BodyNone; kind < BodyKindCount; ++kind)
				{
					struct Heard
					{
						double most, level, off;
					};
					const auto knobs = standing(kind, {{"m1_exciter", static_cast<float>(hand.exciter)}, {"m1_force", hand.force * DEFAULT_STRIKE_FORCE}});
					const auto heard = sideBySide(30, [&](int i)
					{
						const auto out = key(knobs, 21 + 3 * i);
						return Heard{peak(out), loud(out, 0.0, 1.0), astray(out, 21 + 3 * i)};
					});
					double most = -300.0, least = 300.0;
					std::vector<double> off;
					std::printf("    %s on %s:", hand.name, placeOf(kind));
					for (int i = 0; i < 30; ++i)
					{
						const auto &one = heard[static_cast<std::size_t>(i)];
						std::printf(" %.0f/%.0f", one.off, one.level);
						most = std::max(most, one.most);
						if (hand.exciter != ExciterBow || i <= 20) // a bow does not hold the shortest ones everywhere
							least = std::min(least, one.level);
						if (i >= 4 && i <= 20)					   // A1 to A5
							off.push_back(std::abs(one.off));
					}
					std::sort(off.begin(), off.end()); // on a body that takes a lot, the pitch heard may be the one of its wood
					std::printf("\n      peak %.1f dB, the faintest key %.1f dB, half of them within %.1f cents\n", most, least, off[off.size() / 2]);
					ok &= most < 0.0 && least > (hand.exciter == ExciterStrike ? -55.0 : -85.0) && off[off.size() / 2] < (hand.exciter == ExciterBow ? 60.0 : 18.0);
				}
			return check(ok, "every body, under a hammer, a plectrum and a bow, from the lowest key to the highest");
		}

		// Another matter weighs and pulls the same: in tune, but it does not ring the same.
		bool matters()
		{
			bool ok = true;
			for (const int kind : {static_cast<int>(BodyNone), static_cast<int>(BodyGuitar)})
			{
				const auto takes = sideBySide(MATERIAL_COUNT, [kind](int matter) { return key(standing(kind, {{std::string("m1_") + courses::MATTER_ID, 1.0f + matter}}), 48); });
				const auto &steel = takes[MATERIAL_STEEL];
				std::printf("    on %s:\n", placeOf(kind));
				for (int matter = 0; matter < MATERIAL_COUNT; ++matter)
				{
					const auto &out = takes[static_cast<std::size_t>(matter)];
					const double off = std::abs(astray(out, 48)), level = loud(out, 0.0, 1.0) - loud(steel, 0.0, 1.0), shine = bright(out, 0.3, 0.8) - bright(steel, 0.3, 0.8);
					std::printf("    %-14s %+5.1f dB, %+6.1f dB of what shines, %.1f cents away\n", MaterialLibrary::get(matter).name, level, shine, off);
					ok &= off < 35.0 && std::abs(level) < 12.0;
					if (matter == MATERIAL_NYLON || matter == MATERIAL_GUT)
						ok &= shine < (kind == BodyNone ? -10.0 : -5.0); // a light body already takes much of it
				}
			}
			return check(ok, "every matter, on its table and on a guitar: nylon and gut are duller");
		}

		// From a plain string to that of a piano, without a jump. The first steps give the key its three strings.
		bool knob()
		{
			bool ok = true;
			for (int kind = BodyNone + 1; kind < BodyKindCount; ++kind)
			{
				const auto levels = sideBySide(21, [kind](int step) { return loud(key(standing(kind, {{"m1_shape", 0.05f * step}}), 52), 0.0, 1.0); });
				std::printf("    %s:", placeOf(kind));
				for (std::size_t step = 0; step < levels.size(); ++step)
				{
					std::printf(" %.1f", levels[step]);
					ok &= step == 0 || std::abs(levels[step] - levels[step - 1]) < (step <= 2 ? 8.0 : 2.0);
				}
				std::printf(" dB\n");
			}
			return check(ok, "the knob goes from a plain string to that of a piano without a jump");
		}

		// Its bridge comes with a body: what is curved there buzzes.
		bool wraps()
		{
			constexpr int NOTES[]{36, 48, 60, 72};
			const auto shine = sideBySide(8, [&](int i) { return bright(key(standing(BodySitar, {{"m1_string_bridge", static_cast<float>(i % 2 ? FixedBridge : FollowStringSet)}}), NOTES[i / 2], 1.0, 0.6f), 0.2, 0.8); });
			bool ok = true;
			for (std::size_t i = 0; i < shine.size(); i += 2)
			{
				std::printf("    key %d: %.1f dB of what sounds is above 3 kHz on a jawari, %.1f on a flat edge\n", NOTES[i / 2], shine[i], shine[i + 1]);
				ok &= shine[i] > shine[i + 1] + 6.0;
			}
			return check(ok, "on a jawari, a string of a piano sings like one of a sitar");
		}

		// A key held without a sound answers another one through the body, as it did through its own table.
		bool answers()
		{
			const auto left = sideBySide(2 * BodyKindCount, [](int i)
			{
				std::vector<ScenarioEvent> events{ScenarioEvent::noteOn(0.5, 60, 0.8f), ScenarioEvent::noteOff(0.7, 60)};
				if (i % 2)
					events.push_back(ScenarioEvent::noteOn(0.0, 48, 0.02f));
				return loud(render(standing(i / 2), events, 1.8), 1.3, 1.8);
			});
			bool ok = true;
			for (int kind = BodyNone; kind < BodyKindCount; ++kind)
			{
				const double alone = left[static_cast<std::size_t>(2 * kind)], with48 = left[static_cast<std::size_t>(2 * kind + 1)];
				std::printf("    %s: %.1f dB left, %.1f with the octave below held down\n", placeOf(kind), alone, with48);
				ok &= with48 > alone + 6.0;
			}
			return check(ok, "the strings nobody plays answer through every body");
		}

		// Every knob the interface greys is inaudible, and every one it lights is heard, on its own table and on a body.
		bool knobs()
		{
			struct Turn
			{
				int kind, exciter;
				std::string suffix;
				float places[3]; // of a string, not two that mirror each other
				bool heard;
			};
			struct Apart
			{
				double colour = 0.0, wave = -300.0; // dB: the most an octave changes, and what is left of one beside the other
			};
			std::vector<Turn> turns;
			for (const int kind : {static_cast<int>(BodyNone), static_cast<int>(BodyGuitar), static_cast<int>(BodySarod)})
				for (const int exciter : {static_cast<int>(ExciterStrike), static_cast<int>(ExciterPluck)})
					for (const auto &d : ParameterRegistry::definitions())
					{
						if (d.id.rfind("m1_", 0) != 0 || d.max <= d.min)
							continue;
						const auto suffix = d.id.substr(3);
						const bool ofBody = suffix.rfind(body::PREFIX, 0) == 0 && suffix != body::KIND_ID && suffix != body::WOOD_ID && suffix != body::CARRIER_ID;
						const auto known = {"size", "thickness", "tension", "shape", "pos", "pickup", "loss", "tilt", "detune", "force", "hardness", bridge::CURVE_ID};
						if (!ofBody && std::find(known.begin(), known.end(), suffix) == known.end())
							continue;
						ControlContext context{GEOM_STRING, exciter, true};
						context.stringSet = PianoStrings;
						context.piano = true;
						context.body = kind;
						context.table = BodyDesigns::usual(kind).wood;
						context.pickup = BodyDesigns::usual(kind).listen < 1.0;
						const auto at = [&d](double travel) { return static_cast<float>(d.logScale ? d.min * std::pow(static_cast<double>(d.max) / d.min, travel) : d.min + (d.max - d.min) * travel); };
						turns.push_back({kind, exciter, suffix, {at(0.2), at(0.5), at(0.8)}, ModuleControls::view(suffix, context).heard});
					}
			const auto apart = sideBySide(static_cast<int>(turns.size()), [&turns](int i)
			{
				const auto &turn = turns[static_cast<std::size_t>(i)];
				std::vector<std::vector<float>> sounds;
				std::vector<OctaveProfile> colours;
				for (const float value : turn.places)
				{
					sounds.push_back(key(standing(turn.kind, {{"m1_exciter", static_cast<float>(turn.exciter)}, {"m1_" + turn.suffix, value}}), 52));
					colours.emplace_back(sounds.back(), DEFAULT_SAMPLE_RATE, 0, static_cast<std::size_t>(DEFAULT_SAMPLE_RATE));
				}
				Apart apart;
				for (const std::size_t other : {1, 2})
				{
					double left = 0.0, energy = 0.0;
					for (std::size_t s = 0; s < sounds[0].size(); ++s)
					{
						left += std::pow(static_cast<double>(sounds[other][s]) - sounds[0][s], 2.0);
						energy += static_cast<double>(sounds[0][s]) * sounds[0][s];
					}
					apart.colour = std::max(apart.colour, OctaveProfile::difference(colours[0], colours[other]));
					apart.wave = std::max(apart.wave, 0.5 * decibels(left / energy));
				}
				return apart;
			});
			bool ok = true;
			for (std::size_t i = 0; i < turns.size(); ++i)
				if (turns[i].heard ? apart[i].colour < 1.0 && apart[i].wave < -20.0 : apart[i].colour >= 1.0)
				{
					std::printf("    %s on %s, exciter %d: %.2f dB, wave %.1f dB, %s\n", turns[i].suffix.c_str(), placeOf(turns[i].kind), turns[i].exciter, apart[i].colour, apart[i].wave, turns[i].heard ? "lit but not heard" : "greyed but heard");
					ok = false;
				}
			std::printf("    %zu knobs turned\n", turns.size());
			return check(ok, "a knob that is lit is heard, one that is greyed is not");
		}
	}

	bool PianoWiresTest::run()
	{
		bool ok = asBefore();
		ok &= losses();
		ok &= everywhere();
		ok &= matters();
		ok &= knob();
		ok &= wraps();
		ok &= answers();
		ok &= knobs();
		return ok;
	}
}
