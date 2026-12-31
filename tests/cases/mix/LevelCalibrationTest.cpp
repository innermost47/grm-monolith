// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/mix/LevelCalibrationTest.h"
#include "models/strings/StringBridge.hpp"
#include "models/strings/StringSet.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iterator>
#include <string>
#include <utility>
#include <vector>
#include "core/bodies/BodyConstants.hpp"
#include "core/bodies/BodyDesigns.h"
#include "core/engine/CoreConstants.hpp"
#include "core/tuning/Tuning.h"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/MaterialId.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "models/RenderScenario.hpp"
#include "support/render/OfflineRenderer.h"
#include "support/measure/BandEnergy.h"
#include "core/winds/VocalConstants.hpp"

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
								  {"solo voice", GEOM_VOCAL_TRACT, ExciterVoice, 0.0f, {{"m1_voice_style", static_cast<float>(vocal::Solo)}, {"m1_size", 0.17f}}},
								  {"voice that says words", GEOM_VOCAL_TRACT, ExciterVoice, 0.0f, {{"m1_voice_style", static_cast<float>(vocal::Words)}, {"m1_size", 0.17f}}},
								  {"overtone voice", GEOM_VOCAL_TRACT, ExciterVoice, 0.0f, {{"m1_voice_style", static_cast<float>(vocal::Overtone)}, {"m1_size", 0.17f}}},
								  {"closed tube lips", GEOM_CLOSED_TUBE, ExciterLips}, {"cone lips", GEOM_CONE, ExciterLips},
								  // the snare unit at full strainer tension (its level and air coupling at their maximum), under a
								  // snare drum's batter head (far more air than a keytracked membrane moves)
								  {"snare drum", GEOM_MEMBRANE, ExciterStrike, 0.0f, SNARE_DRUM},
								  {"snare drum + snares", GEOM_MEMBRANE, ExciterStrike, 1.0f, SNARE_DRUM}};
		std::vector<Played> played(std::begin(natural), std::end(natural));
		// The same strings on every body, as built: those of a sitar, then those of a piano under its hammers and under a plectrum.
		const Played strung[] = {{"sitar set", GEOM_STRING, ExciterPluck, 0.0f, {{"m1_string_set", static_cast<float>(Sitar)}}},
								 {"piano set", GEOM_STRING, ExciterStrike, 0.0f, {{"m1_string_set", static_cast<float>(PianoStrings)}, {"m1_shape", 1.0f}}},
								 {"plucked piano", GEOM_STRING, ExciterPluck, 0.0f, {{"m1_string_set", static_cast<float>(PianoStrings)}, {"m1_shape", 1.0f}}}};
		for (const auto &set : strung)
			for (int kind = BodySitar; kind < BodyKindCount; ++kind)
			{
				Played string = set;
				for (const auto &[knob, value] : BodyDesigns::knobsOf(BodyDesigns::usual(kind)))
					string.body.emplace_back("m1_" + knob, static_cast<float>(value));
				played.push_back(string);
			}
		for (const auto &p : played)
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
