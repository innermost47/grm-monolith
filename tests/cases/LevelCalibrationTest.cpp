// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/LevelCalibrationTest.h"
#include "models/StringBridge.hpp"
#include "models/StringSet.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>
#include "core/CoreConstants.hpp"
#include "core/Tuning.h"
#include "models/ExciterType.hpp"
#include "models/MaterialId.hpp"
#include "models/ModuleGeom.hpp"
#include "models/RenderScenario.hpp"
#include "support/OfflineRenderer.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		constexpr int NOTE = 48;
		constexpr double MIN_RMS_DB = -40.0;  // quieter than this sounds weak in a mix
		constexpr double MAX_JUMP_DB = 1.0;	  // a body changed while ringing may not get louder than this
		constexpr double CHANGE_SECONDS = 0.3;
		constexpr double WINDOW_SECONDS = 0.02;

		double db(double amplitude) { return 20.0 * std::log10(amplitude + 1e-12); }

		double rmsBetween(const std::vector<float> &samples, double from, double to)
		{
			double energy = 0.0;
			const auto first = static_cast<size_t>(from * DEFAULT_SAMPLE_RATE) * 2, last = std::min(static_cast<size_t>(to * DEFAULT_SAMPLE_RATE) * 2, samples.size());
			for (size_t i = first; i < last; ++i)
				energy += static_cast<double>(samples[i]) * samples[i];
			return std::sqrt(energy / static_cast<double>(std::max<size_t>(1, last - first)));
		}

		double peakBetween(const std::vector<float> &samples, double from, double to)
		{
			double peak = 0.0;
			const auto first = static_cast<size_t>(from * DEFAULT_SAMPLE_RATE) * 2, last = static_cast<size_t>(to * DEFAULT_SAMPLE_RATE) * 2;
			for (size_t i = first; i < std::min(last, samples.size()); ++i)
				peak = std::max(peak, static_cast<double>(std::abs(samples[i])));
			return peak;
		}

		// Integrate a whole band: the lip vibration can lock between harmonics
		// of the keyboard note, and the breath is broadband.
		double bandDb(const std::vector<float> &out, double start, double low, double high)
		{
			const int first = static_cast<int>(start * DEFAULT_SAMPLE_RATE);
			const int length = static_cast<int>(0.3 * DEFAULT_SAMPLE_RATE);
			double power = 0.0;
			for (int bin = static_cast<int>(std::ceil(low * length / DEFAULT_SAMPLE_RATE));
				 bin * DEFAULT_SAMPLE_RATE < high * length; ++bin)
			{
				const double coefficient = 2.0 * std::cos(2.0 * PI * bin / length);
				double prev = 0.0, older = 0.0;
				for (int i = 0; i < length; ++i)
				{
					const double x = out[2 * (first + i)] * (1.0 - std::cos(2.0 * PI * i / length));
					const double next = x + coefficient * prev - older;
					older = prev;
					prev = next;
				}
				power += prev * prev + older * older - coefficient * prev * older;
			}
			return db(std::sqrt(2.0 * power / 1.5) / length);
		}

		bool vocalCoupling(int geom)
		{
			RenderScenario s;
			s.durationSeconds = 2.5;
			s.parameterOverrides = {{"m1_geom", static_cast<float>(geom)}, {"m1_exciter", static_cast<float>(ExciterLips)},
				{"m1_out_mix", 1.0f}, {"m2_geom", 0.0f}, {"m1_lip_vowel", 0.0f}, {"m1_lip_amount", 1.0f}};
			s.events = {ScenarioEvent::noteOn(0, 45, 1.0f),
				ScenarioEvent::parameterChange(0.5, "m1_lip_vowel", 0.5f),
				ScenarioEvent::parameterChange(1.0, "m1_lip_call", 1.0f),
				ScenarioEvent::parameterChange(1.5, "m1_lip_interval", 5.0f),
				ScenarioEvent::parameterChange(2.0, "m1_lip_call", 0.0f),
				ScenarioEvent::parameterChange(2.0, "m1_force", static_cast<float>(PARAM_FORCE_MIN))};
			const auto out = OfflineRenderer().render(s);
			const auto a = [&](double t) { return bandDb(out, t, 900, 1300); };
			const auto i = [&](double t) { return bandDb(out, t, 2100, 2400); };
			const double contrast = a(0.18) - a(0.68) + i(0.68) - i(0.18);
			const double droneA = bandDb(out, 0.18, 60, 200), droneI = bandDb(out, 0.68, 60, 200);
			const double vowelA = a(0.18) - droneA, vowelI = i(0.68) - droneI;
			const double decay = i(0.68) - i(2.18);
			const auto call = [&](double t, int note)
			{
				const double f = Tuning::noteFrequency(note);
				return bandDb(out, t, f - 5, f + 5);
			};
			const double pitchChange = call(1.18, 52) - call(1.18, 50) + call(1.68, 50) - call(1.68, 52);
			const bool ok = contrast > 6 && std::max(vowelA, vowelI) < -10 && std::min(vowelA, vowelI) > -40
				&& decay > 24 && pitchChange > 12 && peakBetween(out, 0, 2.5) < OUTPUT_COMPRESSOR_THRESHOLD;
			std::printf("    [%s] Lips body %d A/I vs drone %.1f/%.1f dB, contrast %.1f, decay %.1f, pitch %.1f dB\n",
				ok ? "ok" : "FAIL", geom, vowelA, vowelI, contrast, decay, pitchChange);
			return ok;
		}

		struct Played
		{
			const char *label;
			int geom;
			int exciter;
			float snares = 0.0f; // the snare unit's strainer
			std::vector<std::pair<std::string, float>> body = {};
		};

		// A 14 in Mylar batter head at its own pitch: the air a real snare drum moves.
		const std::vector<std::pair<std::string, float>> SNARE_DRUM = {
			{"m1_material", 8.0f}, {"m1_keytrack", 0.0f}, {"m1_size", 0.356f}, {"m1_thickness", 0.000076f}, {"m1_tension", 3000.0f}, {"m1_shape", 0.5f}};

		RenderScenario single(const Played &p)
		{
			RenderScenario s;
			s.durationSeconds = 1.0;
			s.parameterOverrides = {{"m1_geom", static_cast<float>(p.geom)}, {"m1_exciter", static_cast<float>(p.exciter)},
									{"m1_snares", p.snares}, {"m1_out_mix", 1.0f}, {"m2_geom", 0.0f}};
			s.parameterOverrides.insert(s.parameterOverrides.end(), p.body.begin(), p.body.end());
			s.events = {ScenarioEvent::noteOn(0.0, NOTE, 1.0f), ScenarioEvent::noteOff(0.8, NOTE)};
			return s;
		}
	}

	bool LevelCalibrationTest::run()
	{
		OfflineRenderer renderer;
		bool ok = true;

		const Played natural[] = {{"string pluck", GEOM_STRING, ExciterPluck}, {"string bow", GEOM_STRING, ExciterBow},
								  {"guitar set", GEOM_STRING, ExciterPluck, 0.0f, {{"m1_string_set", static_cast<float>(ClassicalGuitar)}, {"m1_material", static_cast<float>(MATERIAL_NYLON)}}},
								  {"violin set", GEOM_STRING, ExciterBow, 0.0f, {{"m1_string_set", static_cast<float>(Violin)}}},
								  {"wire harp set", GEOM_STRING, ExciterPluck, 0.0f, {{"m1_string_set", static_cast<float>(WireHarp)}, {"m1_material", static_cast<float>(MATERIAL_BRASS)}}},
								  {"sitar set", GEOM_STRING, ExciterPluck, 0.0f, {{"m1_string_set", static_cast<float>(Sitar)}}},
								  {"guitar + jawari", GEOM_STRING, ExciterPluck, 0.0f, {{"m1_string_set", static_cast<float>(Sitar)}, {"m1_string_bridge", static_cast<float>(GuitarWithJawari)}}},
								  {"sitar with tarab", GEOM_STRING, ExciterPluck, 0.0f, {{"m1_string_set", static_cast<float>(Sitar)}, {"m1_tarab_enabled", 1.0f}}},
								  {"piano felt hammer", GEOM_STRING, ExciterStrike, 0.0f, {{"m1_shape", 1.0f}}},
								  {"bar strike", GEOM_BAR, ExciterStrike}, {"membrane strike", GEOM_MEMBRANE, ExciterStrike},
								  {"bell strike", GEOM_BELL, ExciterStrike}, {"plate strike", GEOM_PLATE, ExciterStrike},
								  {"plate shake", GEOM_PLATE, ExciterShake}, {"open tube blow", GEOM_OPEN_TUBE, ExciterBlow},
								  {"closed tube reed", GEOM_CLOSED_TUBE, ExciterReed}, {"cone reed", GEOM_CONE, ExciterReed},
								  {"vocal tract voice", GEOM_VOCAL_TRACT, ExciterVoice},
								  {"closed tube lips", GEOM_CLOSED_TUBE, ExciterLips}, {"cone lips", GEOM_CONE, ExciterLips},
								  // the snare unit at full strainer tension (its level and air coupling at their maximum), under a
								  // snare drum's batter head (far more air than a keytracked membrane moves)
								  {"snare drum", GEOM_MEMBRANE, ExciterStrike, 0.0f, SNARE_DRUM},
								  {"snare drum + snares", GEOM_MEMBRANE, ExciterStrike, 1.0f, SNARE_DRUM}};
		for (const auto &p : natural)
		{
			const auto out = renderer.render(single(p));
			double energy = 0.0;
			for (float x : out)
				energy += static_cast<double>(x) * x;
			const double peakDb = db(peakBetween(out, 0.0, 1.0));
			const double rmsDb = 10.0 * std::log10(energy / static_cast<double>(out.size()) + 1e-24);
			const bool passed = peakDb < db(OUTPUT_COMPRESSOR_THRESHOLD) && rmsDb > MIN_RMS_DB;
			ok &= passed;
			std::printf("    [%s] %-20s default force: peak %+6.1f dBFS (need < %+.1f), rms %+6.1f dBFS (need > %+.0f)\n",
						passed ? "ok" : "FAIL", p.label, peakDb, db(OUTPUT_COMPRESSOR_THRESHOLD), rmsDb, MIN_RMS_DB);
		}

		for (int geom : {GEOM_CLOSED_TUBE, GEOM_CONE})
			ok &= vocalCoupling(geom);

		struct Change
		{
			const char *label;
			int geom, from, to;
		};
		const Change changes[] = {{"string nylon -> steel", GEOM_STRING, MATERIAL_NYLON, MATERIAL_STEEL},
								  {"bar rosewood -> steel", GEOM_BAR, MATERIAL_ROSEWOOD, MATERIAL_STEEL},
								  {"membrane mylar -> steel", GEOM_MEMBRANE, MATERIAL_MYLAR, MATERIAL_STEEL},
								  {"plate glass -> brass", GEOM_PLATE, MATERIAL_GLASS, MATERIAL_BRASS}};
		for (const auto &c : changes)
		{
			RenderScenario s;
			s.durationSeconds = CHANGE_SECONDS + 2.0 * WINDOW_SECONDS;
			s.parameterOverrides = {{"m1_geom", static_cast<float>(c.geom)}, {"m1_material", static_cast<float>(c.from)},
									{"m1_loss", 0.0002f}, {"m1_out_mix", 1.0f}, {"m2_geom", 0.0f}};
			s.events = {ScenarioEvent::noteOn(0.0, NOTE, 0.5f), ScenarioEvent::parameterChange(CHANGE_SECONDS, "m1_material", static_cast<float>(c.to))};
			const auto out = renderer.render(s);
			// Energy, not peaks: the peak of a sum of modes moves with their phases when their frequencies change.
			const double before = db(rmsBetween(out, CHANGE_SECONDS - WINDOW_SECONDS, CHANGE_SECONDS));
			const double after = db(rmsBetween(out, CHANGE_SECONDS, CHANGE_SECONDS + WINDOW_SECONDS));
			const bool passed = after - before < MAX_JUMP_DB;
			ok &= passed;
			std::printf("    [%s] %-24s while ringing: %+5.1f dB (need < %+.0f)\n", passed ? "ok" : "FAIL", c.label, after - before, MAX_JUMP_DB);
		}
		return ok;
	}
}
