// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/winds/BreathPlayTest.h"
#include <juce_core/juce_core.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
#include "core/bodies/NetworkSolver.h"
#include "core/engine/ModularVoice.h"
#include "core/modules/ParameterRegistry.h"
#include "core/projects/PresetState.h"
#include "core/scenes/SavedParameters.h"
#include "core/tuning/Tuning.h"
#include "core/winds/BreathKnobs.hpp"
#include "core/winds/FluteConstants.hpp"
#include "core/winds/Flutes.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		using Sound = std::vector<double>;
		constexpr int HARMONICS = 4;

		bool check(bool condition, const char *what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what);
			return condition;
		}

		double level(const Sound &x)
		{
			double sum = 0.0;
			for (double v : x)
				sum += v * v;
			return 10.0 * std::log10(sum / static_cast<double>(x.size()) + 1e-30);
		}

		double partial(const Sound &x, double hz)
		{
			double re = 0.0, im = 0.0;
			for (std::size_t i = 0; i < x.size(); ++i)
			{
				const double w = 0.5 - 0.5 * std::cos(2.0 * PI * i / x.size()), a = 2.0 * PI * hz * i / DEFAULT_SAMPLE_RATE;
				re += w * x[i] * std::cos(a);
				im += w * x[i] * std::sin(a);
			}
			return std::hypot(re, im);
		}

		// One flute, held, and whoever blows it.
		class Flutist
		{
		public:
			explicit Flutist(int made, int called = -1) : spec(flutes::SPECS[made])
			{
				settings = ParameterRegistry::defaults();
				set("geom", spec.geom);
				set("exciter", ExciterBlow);
				set(flutes::PARAMETER, called < 0 ? made : called);
				set("size", Flutes::length(spec));
				set("thickness", spec.bore);
				set("pos", PARAM_POSITION_MIN);
				set("pickup", spec.geom == GEOM_CLOSED_TUBE ? PARAM_POSITION_MAX : PARAM_POSITION_MIN);
				set("force", flutes::FORCE);
				set("breathing", EndlessBreath);
				for (const auto &knob : flutes::JET)
					set(knob.id, spec.jet.*knob.value * knob.shown);
				set(flutes::PIPES_ID, spec.jet.pipes);
				settings.values.at("m2_geom") = GEOM_OFF;
			}
			void set(const std::string &suffix, double value) { settings.values.at("m1_" + suffix) = static_cast<float>(value); }
			void play(double velocity = 0.7)
			{
				NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model);
				voice->start(*model, note(), velocity, DEFAULT_SAMPLE_RATE);
			}
			void turn() // a knob, under the note
			{
				NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model);
				voice->updateLiveParams(*model, DEFAULT_SAMPLE_RATE, 1u);
			}
			Sound hear(double seconds)
			{
				Sound out(static_cast<std::size_t>(seconds * DEFAULT_SAMPLE_RATE));
				for (auto &sample : out)
				{
					voice->tick(*model);
					sample = voice->getModuleOutput(0);
				}
				return out;
			}
			Sound settle(double wheel)
			{
				hand().vibrato = wheel;
				hear(0.7);
				return hear(0.3);
			}
			HandControls &hand() { return voice->hand(0); }
			int note() const { return spec.lowest + 5; }
			double hz() const { return Tuning::noteFrequency(note()); }
			int harmonic(const Sound &x) const // the strongest
			{
				int best = 1;
				double most = 0.0;
				for (int n = 1; n <= HARMONICS; ++n)
					for (int cents = -60; cents <= 60; cents += 6)
						if (const double a = partial(x, n * hz() * std::pow(2.0, cents / 1200.0)); a > most)
						{
							most = a;
							best = n;
						}
				return best;
			}

		private:
			const FluteSpec &spec;
			Settings settings;
			std::unique_ptr<Model> model = std::make_unique<Model>();
			std::unique_ptr<ModularVoice> voice = std::make_unique<ModularVoice>();
		};

		bool wheelBlows()
		{
			bool ok = true;
			for (int id = FluteFree + 1; id < FluteCount; ++id)
			{
				Flutist who(id);
				who.play();
				const auto usual = who.settle(0.0), swelled = who.settle(0.15);
				double leapt = -1.0, back = -1.0;
				int top = 1;
				for (double wheel = 0.2; wheel <= 1.01; wheel += 0.1)
					if (const int now = who.harmonic(who.settle(wheel)); now > 1 && leapt < 0.0)
						leapt = wheel;
					else
						top = std::max(top, now);
				const double loudest = level(who.settle(1.0));
				for (double wheel = 0.9; wheel >= -0.01; wheel -= 0.1)
					if (who.harmonic(who.settle(std::max(0.0, wheel))) == 1 && back < 0.0)
						back = std::max(0.0, wheel);
				const auto rested = who.settle(0.0);
				std::printf("  %s: %+.1f dB a little harder, harmonic %d from %.1f of the wheel, back at %.1f, %+.1f dB at the hardest\n", flutes::SPECS[id].name,
					level(swelled) - level(usual), top, leapt, back, loudest - level(usual));
				ok &= check(level(swelled) > level(usual) + 0.5 && who.harmonic(swelled) == 1, "a little more breath swells the note");
				ok &= check(leapt > 0.0 && top >= (flutes::SPECS[id].geom == GEOM_CLOSED_TUBE ? 3 : 2), "blown hard, it leaps to its next harmonic");
				ok &= check(loudest > level(usual) + 3.0, "at the hardest, it is the loudest");
				ok &= check(back >= 0.0 && back <= leapt, "it comes back lower than it left");
				ok &= check(std::abs(level(rested) - level(usual)) < 1.0 && who.harmonic(rested) == 1, "the wheel back at rest, the note is as it was struck");
			}
			return ok;
		}

		bool lipsOpen()
		{
			Flutist narrow(FluteConcert), usual(FluteConcert), wide(FluteConcert);
			narrow.set(flutes::PLAY[0].id, 0.1);
			wide.set(flutes::PLAY[0].id, 0.9);
			narrow.play(), usual.play(), wide.play();
			const auto less = narrow.settle(0.0), plain = usual.settle(0.0), more = wide.settle(0.0);
			std::printf("  lips: %+.1f dB nearly shut, %+.1f dB wide open\n", level(less) - level(plain), level(more) - level(plain));
			bool ok = check(level(less) < level(plain) - 4.0 && level(more) > level(plain) + 4.0, "the lips make it louder or softer");
			ok &= check(narrow.harmonic(less) == 1 && wide.harmonic(more) == 1, "and leave it in its register");

			Flutist leaning(FluteConcert);
			leaning.set(flutes::PITCH_WHEEL_ID, 1.0);
			leaning.play();
			leaning.settle(0.0);
			leaning.hand().wheel = 1.0;
			const auto leant = leaning.settle(0.0);
			return ok & check(level(leant) > level(plain) + 4.0 && partial(leant, leaning.hz()) > 2.0 * partial(leant, leaning.hz() * std::pow(2.0, 1.0 / 6.0)), "the pitch wheel can open them, without a bend");
		}

		bool breathController()
		{
			Flutist who(FluteBansuri);
			who.play();
			const auto usual = who.settle(0.0);
			const auto blown = [&](double amount) { who.hand().blown = amount; return who.settle(0.0); };
			const double half = level(blown(0.5)), soft = level(blown(0.3));
			const auto hard = blown(1.0);
			const double none = level(blown(0.0));
			blown(0.5);
			std::printf("  breath controller: %+.1f dB at the half, %+.1f under it, %.0f at nothing\n", half - level(usual), soft - level(usual), none - level(usual));
			bool ok = check(std::abs(half - level(usual)) < 1.0, "half a breath is the breath the note asks for");
			ok &= check(soft < level(usual) - 3.0 && soft > level(usual) - 20.0 && none < level(usual) - 40.0, "less of it fades, none is silence");
			return ok & check(who.harmonic(hard) == 2 && who.harmonic(blown(0.5)) == 1, "all of it is the octave, and the note comes back from there");
		}

		bool vibrato()
		{
			const auto swing = [](double depth, double from)
			{
				Flutist who(FluteConcert);
				who.set(flutes::VIBRATO_ID, depth);
				who.set(flutes::PLAY[2].id, 5.0);
				who.set(flutes::PLAY[3].id, 600.0);
				who.play();
				who.hear(from);
				double least = 1e9, most = -1e9;
				for (int i = 0; i < 20; ++i)
				{
					const double now = level(who.hear(0.02));
					least = std::min(least, now);
					most = std::max(most, now);
				}
				return most - least;
			};
			const double still = swing(0.0, 1.5), early = swing(30.0, 0.18), late = swing(30.0, 1.5);
			std::printf("  vibrato: %.1f dB without, %.1f dB before its delay, %.1f dB after\n", still, early, late);
			return check(late > still + 1.0 && early < still + 1.0, "it settles in once the note is held");
		}

		// The hardest strokes speak a register higher; the others stay as they were.
		bool hardKeysLeap()
		{
			bool ok = true;
			for (int id = FluteFree + 1; id < FluteCount; ++id)
			{
				bool low = true, high = true;
				double before = 0.0, after = 0.0;
				for (double velocity : {0.3, 0.5, 0.7, 0.74, 0.76, 0.85, 1.0})
				{
					Flutist who(id);
					who.set(flutes::LEAP_ID, 25.0);
					who.play(velocity);
					const auto x = who.settle(0.0);
					if (velocity < 0.75)
					{
						Flutist plain(id);
						plain.play(velocity);
						low &= x == plain.settle(0.0);
						before = level(x);
					}
					else
					{
						high &= who.harmonic(x) == (flutes::SPECS[id].geom == GEOM_CLOSED_TUBE ? 3 : 2);
						after = after == 0.0 ? level(x) : after;
						if (who.harmonic(x) != (flutes::SPECS[id].geom == GEOM_CLOSED_TUBE ? 3 : 2))
							std::printf("  %s struck at %.2f speaks harmonic %d (%.1f dB; its harmonics %.0f %.0f %.0f)\n", flutes::SPECS[id].name, velocity, who.harmonic(x), level(x), 20.0 * std::log10(partial(x, who.hz())), 20.0 * std::log10(partial(x, 2.0 * who.hz())), 20.0 * std::log10(partial(x, 3.0 * who.hz())));
					}
				}
				std::printf("  %s: %+.1f dB as it leaps\n", flutes::SPECS[id].name, after - before);
				ok &= check(low, "a softer key is untouched") & check(high, "a hard key leaps") & check(std::abs(after - before) < 8.0, "higher before it is louder");
			}
			return ok;
		}

		// The film goes on and off, and along the pipe, while the note is held: nothing of it jumps (LiveChange), and it ends where a new note would be.
		bool filmGlued()
		{
			const auto shine = [](const Flutist &who, const Sound &x) { double sum = 0.0; for (int k = 1; k * who.hz() < 9000.0; ++k) sum += k * who.hz() > 3000.0 ? std::pow(partial(x, k * who.hz()), 2.0) : 0.0; return 10.0 * std::log10(sum + 1e-30); };
			Flutist who(FluteDizi), bare(FluteDizi);
			bare.set(flutes::FILM_ID, 0.0);
			who.play(1.0), bare.play(1.0);
			const auto with = who.settle(0.0), without = bare.settle(0.0);
			who.set(flutes::FILM_ID, 0.0), bare.set(flutes::FILM_ID, 1e3 * flutes::SPECS[FluteDizi].jet.membraneAt);
			who.turn(), bare.turn();
			const auto off = who.settle(0.0), on = bare.settle(0.0);
			std::printf("  film: %.0f dB of shine with it, %.0f without; taken off %.0f, glued %.0f\n", shine(who, with), shine(who, without), shine(who, off), shine(who, on));
			return check(shine(who, with) > shine(who, without) + 6.0 && std::abs(shine(who, off) - shine(who, without)) < 3.0 && std::abs(shine(who, on) - shine(who, with)) < 3.0, "a film is glued or taken off under a held note");
		}

		bool madeAgain()
		{
			bool same = true;
			for (int id = FluteFree + 1; id < FluteCount; ++id)
			{
				Flutist own(id), other(id, id == FluteConcert ? FluteNey : FluteConcert);
				own.play(), other.play();
				same &= own.hear(0.4) == other.hear(0.4);
			}
			return check(same, "with its knobs, any flute is made again from any other");
		}

		bool olderSounds()
		{
			bool ok = true;
			for (int id = FluteFree; id < FluteCount; ++id)
			{
				juce::XmlElement sound("PARAMETERS");
				SavedParameters(sound).add(juce::String("m1_") + flutes::PARAMETER, id);
				PresetState::upgrade(sound);
				const SavedParameters now(sound);
				for (const auto &knob : flutes::JET)
					ok &= std::abs(now.value(juce::String("m1_") + knob.id, -1.0) - flutes::SPECS[id].jet.*knob.value * knob.shown) < 1e-9;
				ok &= (now.value(juce::String("m1_") + flutes::PIPES_ID, -1.0) > 0.5) == flutes::SPECS[id].jet.pipes;
				ok &= now.value(juce::String("m1_") + flutes::WHEEL_ID, -1.0) == 0.0;
			}
			bool held = check(ok, "a flute saved before its knobs finds them where it was, and its wheel does what it did");

			juce::XmlElement mine("PARAMETERS");
			SavedParameters(mine).add(juce::String("m1_") + flutes::PARAMETER, FluteNey);
			SavedParameters(mine).add(juce::String("m1_") + flutes::PIPES_ID, 0.0);
			SavedParameters(mine).add(juce::String("m1_") + flutes::JET[0].id, 21.0);
			PresetState::upgrade(mine);
			return held & check(SavedParameters(mine).value(juce::String("m1_") + flutes::JET[0].id, 0.0) == 21.0, "one the artist has made keeps its own");
		}
	}

	bool BreathPlayTest::run()
	{
		bool ok = wheelBlows();
		ok &= lipsOpen();
		ok &= breathController();
		ok &= vibrato();
		ok &= filmGlued();
		ok &= hardKeysLeap();
		ok &= madeAgain();
		return ok & olderSounds();
	}
}
