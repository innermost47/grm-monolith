// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/winds/FluteFingersTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "core/modules/ParameterRegistry.h"
#include "core/tuning/Tuning.h"
#include "core/winds/BreathBrush.h"
#include "core/winds/FluteConstants.hpp"
#include "core/winds/Flutes.h"
#include "support/stage/PhraseStage.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		constexpr double QUARTER = PhraseStage::QUARTER_SAMPLES, SECONDS = 60.0 / PhraseStage::BPM;

		bool check(bool condition, const char *what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what);
			return condition;
		}
		void still(Settings &settings)
		{
			const std::string module = ParameterRegistry::modulePrefix(0);
			for (const char *knob : {"breathing", "blow_vibrato", "blow_leap"})
				settings.values[module + knob] = 0.0f;
		}
		Phrase held(int note, double quarters)
		{
			Phrase phrase;
			phrase.enabled = phrase.flute = true;
			phrase.length = phrase.loopEnd = quarters;
			phrase.notes = {{0.0, quarters, note, 0.6f}};
			return phrase;
		}
		double partial(const std::vector<float> &x, double hz, double from, double to) // dB, between two quarters
		{
			const auto first = static_cast<std::size_t>(from * QUARTER), last = std::min(x.size(), static_cast<std::size_t>(to * QUARTER));
			double re = 0.0, im = 0.0;
			for (auto i = first; i < last; ++i)
			{
				const double t = static_cast<double>(i - first), window = 0.5 - 0.5 * std::cos(2.0 * PI * t / static_cast<double>(last - first));
				re += window * x[i] * std::cos(2.0 * PI * hz * t / DEFAULT_SAMPLE_RATE);
				im += window * x[i] * std::sin(2.0 * PI * hz * t / DEFAULT_SAMPLE_RATE);
			}
			return 10.0 * std::log10((re * re + im * im) / std::pow(static_cast<double>(last - first), 2.0) + 1e-24);
		}

		// Each flute, against what the engine aims at.
		bool tells()
		{
			bool ok = true;
			for (const auto &[preset, holes, natural, stopped] : {std::tuple{"Bansuri", true, false, false}, {"Concert Flute", true, false, false}, {"Fujara", false, true, false}, {"Pan Flute", false, false, true}, {"Sitar", false, false, false}})
			{
				PhraseStage stage(preset, true);
				const auto &sound = stage.model->modules[0];
				const auto fingers = Flutes::fingers(sound);
				const bool flute = Flutes::is(sound);
				bool right = fingers.there == flute && fingers.holes == holes && fingers.natural == natural && (!flute || fingers.stopped == stopped);
				if (natural)
					for (int key = 24; key < 110; ++key)
						if (const int said = fingers.harmonicOf(key), aimed = Flutes::harmonic(sound, Tuning::noteFrequency(key)); said != aimed)
						{
							std::printf("  key %d: harmonic %d, the engine aims at %d\n", key, said, aimed);
							right = false;
						}
				if (flute)
					for (int key = 0; key < 128; ++key)
						right &= fingers.fingering(key) >= fingers.first() && fingers.fingering(key) < fingers.first() + fingers.stage() && fingers.fingering(key) + fingers.stage() * fingers.stageOf(key) == key;
				std::printf("  %-14s lowest %.2f%s%s%s\n", preset, fingers.lowest, fingers.holes ? ", finger holes" : "", fingers.natural ? ", its harmonics" : "", fingers.stopped ? ", stopped" : "");
				ok &= right;
			}
			return check(ok, "fingers and harmonics are those the engine aims at");
		}

		bool climbs()
		{
			bool ok = true;
			for (const auto &[preset, note] : {std::pair{"Bansuri", 67}, {"Concert Flute", 72}, {"Quena", 67}, {"Shakuhachi", 65}})
			{
				PhraseStage stage(preset, true, still);
				const auto &sound = stage.model->modules[0];
				auto phrase = held(note, 8.0);
				const bool stopped = Flutes::fingers(sound).stopped;
				BreathBrush::climb(phrase, 3.0, 6.0, stopped);
				const auto spans = BreathBrush::climbed(phrase, phrase.notes[0], stopped);
				stage.data->phrases.set({0, 0}, phrase);
				stage.play(0.0, 8.0, RENDER_BLOCK_SIZE);
				const double hz = Tuning::noteFrequency(note);
				const auto over = [&](double from, double to) { return partial(stage.stem, hz, from, to) - partial(stage.stem, 2.0 * hz, from, to); };
				std::printf("  %-14s the note over its octave: %.1f dB, %.1f in the climb, %.1f after it\n", preset, over(1.5, 2.8), over(4.0, 5.8), over(6.8, 7.9));
				ok &= over(1.5, 2.8) > 0.0 && over(4.0, 5.8) < 0.0 && over(6.8, 7.9) > 0.0 && spans.size() == 1 && std::abs(spans[0].start - 3.0) < 0.1 && std::abs(spans[0].end() - 6.0) < 0.1;
				BreathBrush::calm(phrase, 3.0, 6.0);
				ok &= BreathBrush::climbed(phrase, phrase.notes[0], stopped).empty();
			}
			return check(ok, "Climb makes the note leap where it is drawn, and come back");
		}

		bool shakes()
		{
			bool ok = true;
			for (const bool stopped : {false, true})
				for (const float base : {0.5f, 0.68f, 0.9f})
					for (const float depth : {0.0f, 0.06f, 0.3f})
					{
						auto phrase = held(67, 8.0);
						phrase.curve(BREATH_LANE) = {{0.0, base}, {8.0, base}};
						const auto before = BreathBrush::climbed(phrase, phrase.notes[0], stopped).size();
						BreathBrush::vibrato(phrase, 2.0, 6.0, depth, 5.0, SECONDS, stopped);
						const auto &curve = phrase.curve(BREATH_LANE);
						float least = 1.0f, most = 0.0f;
						int turns = 0;
						for (std::size_t i = 1; i < curve.size(); ++i)
						{
							least = std::min(least, curve[i].value);
							most = std::max(most, curve[i].value);
							turns += curve[i - 1].value <= base && curve[i].value > base;
						}
						ok &= BreathBrush::climbed(phrase, phrase.notes[0], stopped).size() == before && std::abs(Phrase::valueAt(curve, 1.0, false) - base) < 1e-4f && std::abs(Phrase::valueAt(curve, 7.0, false) - base) < 1e-4f;
						if (depth == 0.0f)
							ok &= most - least < 1e-4f;
						else if (depth < 0.1f && base == 0.5f)
							ok &= std::abs(turns - 4.0 * SECONDS * 5.0) <= 1.5 && std::abs(most - base - depth) < 0.01f && std::abs(base - depth - least) < 0.01f;
					}
			ok = check(ok, "Vibrato swings around the breath at its rate, and never changes the stage");
			PhraseStage stage("Bansuri", true, still), bare("Bansuri", true, still);
			auto phrase = held(67, 8.0);
			bare.data->phrases.set({0, 0}, phrase);
			BreathBrush::vibrato(phrase, 2.0, 8.0, 0.06f, 5.0, SECONDS, false);
			stage.data->phrases.set({0, 0}, phrase);
			stage.play(0.0, 7.5, RENDER_BLOCK_SIZE);
			bare.play(0.0, 7.5, RENDER_BLOCK_SIZE);
			const double hz = Tuning::noteFrequency(67);
			const auto side = [&](const std::vector<float> &x) { return std::max(partial(x, hz - 5.0, 4.0, 7.4), partial(x, hz + 5.0, 4.0, 7.4)) - partial(x, hz, 4.0, 7.4); };
			std::printf("  5 Hz beside the note: %.1f dB, %.1f without it\n", side(stage.stem), side(bare.stem));
			return ok & check(side(stage.stem) > side(bare.stem) + 10.0, "and it is heard");
		}
	}

	bool FluteFingersTest::run()
	{
		bool ok = tells();
		ok &= climbs();
		return shakes() && ok;
	}
}
