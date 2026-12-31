// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/changes/ControlEffectTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <future>
#include <iterator>
#include <limits>
#include <memory>
#include <string>
#include "core/engine/ModularVoice.h"
#include "core/modules/ModuleControls.h"
#include "core/modules/ParameterRegistry.h"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "models/RenderScenario.hpp"
#include "core/bodies/topologies/VocalTractTopology.h"
#include "support/measure/OctaveProfile.h"
#include "support/render/OfflineRenderer.h"
#include "support/reference/RoomFinishOverrides.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		constexpr int NOTE = 60;
		constexpr double HELD_FROM = 0.05, RELEASE_AT = 1.0, END = 1.6;
		// Three points of travel: a position knob is symmetric (a string plucked at 20 % sounds as at 80 %).
		constexpr double TRAVELS[] = {0.2, 0.5, 0.8};

		struct Played
		{
			const char *name;
			int exciter;
			int geom;
			int voiceStyle = vocal::Choir;
			int note = NOTE;
		};
		// The body each exciter plays best, in ExciterType order.
		constexpr Played PLAYED[EXCITER_TYPE_COUNT] = {{"strike", ExciterStrike, GEOM_BAR},	   {"pluck", ExciterPluck, GEOM_STRING},
									 {"bow", ExciterBow, GEOM_STRING},		   {"blow", ExciterBlow, GEOM_OPEN_TUBE},
									 {"reed", ExciterReed, GEOM_CLOSED_TUBE}, {"voice", ExciterVoice, GEOM_VOCAL_TRACT},
									 {"shake", ExciterShake, GEOM_PLATE}, {"lips", ExciterLips, GEOM_CLOSED_TUBE}};
		// The only voice whose tract follows the harmonic knob, on a throat singer's low drone: over a high note the
		// harmonics soon pass the highest second resonance a tongue can shape.
		constexpr Played OVERTONE{"overtone", ExciterVoice, GEOM_VOCAL_TRACT, vocal::Overtone, 45};
		constexpr Played WORDS{"words", ExciterVoice, GEOM_VOCAL_TRACT, vocal::Words};

		// About the smallest change of level a listener hears (Zwicker & Fastl, Psychoacoustics, 2007, ch. 7).
		constexpr double JUST_AUDIBLE_DB = 1.0;

		const char *const KNOBS[] = {"pitch", "size", "thickness", "tension", "shape", "pos", "pickup", "loss",
									 "tilt", "detune", "force", "hardness", "release", vocal::HARMONIC_ID, vocal::RING_ID, vocal::FOLDS_ID, vocal::FADE_ID, vocal::BELLY_ID};

		const ParamDef &definition(const std::string &id)
		{
			for (const auto &d : ParameterRegistry::definitions())
				if (d.id == id)
					return d;
			static const ParamDef none;
			return none;
		}

		float at(const ParamDef &d, double travel)
		{
			if (d.logScale)
				return static_cast<float>(d.min * std::pow(static_cast<double>(d.max) / d.min, travel));
			return static_cast<float>(d.min + (d.max - d.min) * travel);
		}

		std::vector<float> render(const Played &p, const std::string &knob, float value)
		{
			RenderScenario s;
			s.durationSeconds = END;
			s.parameterOverrides = {{"m1_geom", static_cast<float>(p.geom)}, {"m1_exciter", static_cast<float>(p.exciter)},
									{std::string("m1_") + vocal::STYLE_ID, static_cast<float>(p.voiceStyle)},
									{"m1_out_mix", 1.0f}, {"m2_geom", 0.0f}};
			if (p.exciter == ExciterVoice && p.geom == GEOM_VOCAL_TRACT)
				s.parameterOverrides.push_back({"m1_size", static_cast<float>(VocalTractTopology::REFERENCE_LENGTH)}); // a singer's, not a module's
			if (knob == "lip_interval")
				s.parameterOverrides.push_back({"m1_lip_call", 0.8f});
			RoomFinishOverrides::appendDeadest(s.parameterOverrides);
			s.parameterOverrides.push_back({"m1_" + knob, value});
			s.events = {ScenarioEvent::noteOn(0.0, p.note, 1.0f), ScenarioEvent::noteOff(RELEASE_AT, p.note)};
			return OfflineRenderer().render(s);
		}

		// An explicit step hardness gives an independent reference for the keyboard curve.
		std::vector<double> playNote(const Model &model, double velocity, double hardness = SEQ_ARTICULATION_INHERIT)
		{
			// Start at the armed voice's pitch so a pitch transition cannot affect the comparison.
			auto voice = std::make_unique<ModularVoice>();
			if (hardness == SEQ_ARTICULATION_INHERIT)
				voice->start(model, A4_MIDI_NOTE, velocity, DEFAULT_SAMPLE_RATE);
			else
			{
				voice->arm(model, DEFAULT_SAMPLE_RATE);
				voice->triggerModule(0, A4_MIDI_NOTE, velocity, model, DEFAULT_SAMPLE_RATE, {SEQ_ARTICULATION_INHERIT, hardness});
			}
			std::vector<double> samples(static_cast<std::size_t>(DEFAULT_SAMPLE_RATE * RELEASE_AT));
			for (auto &sample : samples)
			{
				voice->tick(model);
				sample = voice->getModuleOutput(0);
			}
			return samples;
		}

		bool keyboardVelocity(const Played &p)
		{
			auto model = std::make_unique<Model>();
			auto &body = model->modules[0];
			body.geom = p.geom;
			body.exciter = p.exciter;
			body.outMix = 1.0;
			body.hardness = TRAVELS[std::size(TRAVELS) - 1]; // Cross the jet's overblow threshold.

			constexpr float soft = 64.0f / 127.0f;
			const double amount = std::pow(soft, MIDI_VELOCITY_HARDNESS_CURVE);
			const auto keyboard = playNote(*model, soft);
			const auto reference = playNote(*model, soft, amount);
			const auto harder = playNote(*model, soft, 1.0);
			const auto stronger = playNote(*model, 1.0, amount);
			const auto full = playNote(*model, 1.0);
			const auto difference = [](const auto &a, const auto &b) {
				double energy = 0.0, error = 0.0;
				for (std::size_t i = 0; i < a.size(); ++i)
				{
					energy += a[i] * a[i];
					const double delta = a[i] - b[i];
					error += delta * delta;
				}
				return energy > 0.0 ? std::sqrt(error / energy) : std::numeric_limits<double>::quiet_NaN();
			};
			const double midError = difference(keyboard, reference);
			const double fullError = difference(full, playNote(*model, 1.0, 1.0));
			const double hardness = difference(keyboard, harder);
			const double force = difference(keyboard, stronger);
			const bool ok = midError < GOLDEN_TOLERANCE && fullError < GOLDEN_TOLERANCE
				&& std::isfinite(hardness) && hardness > GOLDEN_TOLERANCE && std::isfinite(force) && force > GOLDEN_TOLERANCE;
			std::printf("    [%s] %s velocity relative RMS errors (64, 127): %.3g, %.3g; force delta %.3g, hardness delta %.3g\n",
						ok ? "ok" : "FAIL", p.name, midError, fullError, force, hardness);
			return ok;
		}

		double effect(const Played &p, const std::string &knob)
		{
			const auto &d = definition("m1_" + knob);
			const auto frame = [](double seconds) { return static_cast<std::size_t>(seconds * DEFAULT_SAMPLE_RATE); };
			std::vector<OctaveProfile> held, tail;
			for (double travel : TRAVELS)
			{
				const auto out = render(p, knob, at(d, travel));
				held.emplace_back(out, DEFAULT_SAMPLE_RATE, frame(HELD_FROM), frame(RELEASE_AT));
				tail.emplace_back(out, DEFAULT_SAMPLE_RATE, frame(RELEASE_AT), frame(END));
			}
			double largest = 0.0;
			for (std::size_t a = 0; a < held.size(); ++a)
				for (std::size_t b = a + 1; b < held.size(); ++b)
					largest = std::max({largest, OctaveProfile::difference(held[a], held[b]), OctaveProfile::difference(tail[a], tail[b])});
			return largest;
		}
	}

	bool ControlEffectTest::run()
	{
		// Every greyed knob, on every body and exciter (keytracked, as a module starts), and the knobs an
		// exciter names (and the loss under a shaker) on the body it plays best. Bodies render in parallel.
		struct Check
		{
			Played played;
			std::string knob;
			bool heard;
		};
		std::vector<Check> checks;
		for (int geom = GEOM_OFF + 1; geom < GEOM_COUNT; ++geom)
			for (int exciter = 0; exciter < EXCITER_TYPE_COUNT; ++exciter)
				for (const char *knob : KNOBS)
					if (!ModuleControls::view(knob, {geom, exciter, true}).heard)
						checks.push_back({{PLAYED[exciter].name, exciter, geom}, knob, false});
		for (const auto &p : PLAYED)
			for (const char *knob : {"force", "hardness", "pos", "loss"})
				if (ModuleControls::view(knob, {p.geom, p.exciter, true, p.voiceStyle}).heard)
					checks.push_back({p, knob, true});
		checks.push_back({OVERTONE, vocal::HARMONIC_ID, true});
		for (const char *knob : {vocal::RING_ID, vocal::FOLDS_ID, vocal::FADE_ID, vocal::BELLY_ID})
			checks.push_back({PLAYED[ExciterVoice], knob, true});

		for (const char *knob : KNOBS) // a mouth that says words is another way to be heard
			if (const bool heard = ModuleControls::view(knob, {WORDS.geom, WORDS.exciter, true, WORDS.voiceStyle}).heard; !heard)
				checks.push_back({WORDS, knob, false});
		for (const char *knob : {"force", "hardness", "size", vocal::RING_ID, vocal::FOLDS_ID, vocal::FADE_ID, vocal::BELLY_ID, "mouth_jaw", "mouth_tongue", "mouth_height", "mouth_lips", "mouth_larynx", "mouth_velum"})
			checks.push_back({WORDS, knob, true});

		std::vector<std::future<double>> effects;
		for (const auto &c : checks)
			effects.push_back(std::async(std::launch::async, [&c] { return effect(c.played, c.knob); }));

		bool ok = true;
		int greyed = 0;
		double loudestGreyed = 0.0, softestHeard = 1e9;
		for (std::size_t i = 0; i < checks.size(); ++i)
		{
			const auto &c = checks[i];
			const double db = effects[i].get();
			const bool right = c.heard ? db >= JUST_AUDIBLE_DB : db < JUST_AUDIBLE_DB;
			if (c.heard)
				softestHeard = std::min(softestHeard, db);
			else
			{
				++greyed;
				loudestGreyed = std::max(loudestGreyed, db);
			}
			if (!right)
			{
				std::printf("    [FAIL] %s on %s (body %d): %.1f dB, %s\n", c.knob.c_str(), c.played.name, c.played.geom, db,
							c.heard ? "shown but not heard" : "greyed but heard");
				ok = false;
			}
		}
		std::printf("    [%s] %d greyed knobs, the loudest changes %.1f dB; %zu named knobs, the softest changes %.1f dB (heard from %.0f dB)\n",
					ok ? "ok" : "FAIL", greyed, loudestGreyed, checks.size() - greyed, softestHeard, JUST_AUDIBLE_DB);
		for (const auto &p : PLAYED)
			ok = keyboardVelocity(p) && ok;
		for (auto knob : {"lip_call", "lip_interval", "lip_toot", "lip_nose", "lip_shut", "mouth_jaw", "mouth_tongue", "mouth_height", "mouth_lips", "mouth_larynx"})
		{
			const auto low = render(PLAYED[ExciterLips], knob, 0.0f);
			const auto high = render(PLAYED[ExciterLips], knob, 1.0f);
			double delta = 0.0, energy = 0.0;
			for (size_t i = 0; i < low.size(); ++i)
			{
				delta += std::pow(low[i] - high[i], 2);
				energy += low[i] * low[i];
			}
			const bool changed = std::isfinite(delta) && energy > 0.0 && delta > 0.0001 * energy;
			std::printf("    [%s] %s relative difference %.3f\n", changed ? "ok" : "FAIL", knob, std::sqrt(delta / energy));
			ok &= changed;
		}
		return ok;
	}
}
