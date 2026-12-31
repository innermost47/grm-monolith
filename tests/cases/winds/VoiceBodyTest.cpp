// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/winds/VoiceBodyTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>
#include "core/bodies/topologies/VocalTractTopology.h"
#include "core/engine/CoreConstants.hpp"
#include "core/player/AirwayAcoustics.h"
#include "core/player/BreathConstants.hpp"
#include "core/player/Mouth.h"
#include "core/player/Physiques.hpp"
#include "core/player/Player.h"
#include "core/winds/MouthConstants.hpp"
#include "core/winds/VocalConstants.hpp"
#include "core/winds/Vowels.h"
#include "models/RenderScenario.hpp"
#include "support/render/OfflineRenderer.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		constexpr double RATE = DEFAULT_SAMPLE_RATE, UP = 1.5, TURNED = 1.8; // s, when the key comes up, and when a knob moves after it

		// Means for French men, Tubach (Calliope, 1989), as quoted by others: a landmark, not a target.
		struct Landmark { const char *start; double first, second; };
		constexpr Landmark FRENCH[] = {{"Ay", 365.0, 1961.0}, {"Oh", 383.0, 793.0}, {"U ", 300.0, 1750.0}, {"Eu", 381.0, 1417.0}, {"Oe", 517.0, 1391.0}};
		constexpr double FAR_FIRST = 0.20, FAR_SECOND = 0.15; // no two of these vowels are that close on both

		bool vowels()
		{
			bool ok = true;
			for (int i = 0; i < Vowels::COUNT; ++i)
				ok &= Vowels::of(Vowels::all()[static_cast<std::size_t>(i)].gesture) == i;
			MouthGesture turned = Vowels::all()[3].gesture;
			turned.jaw += 0.05;
			ok &= Vowels::of(turned) == Vowels::NONE;
			for (const auto &mark : FRENCH)
				for (const auto &[name, gesture] : Vowels::all())
					if (std::string(name).rfind(mark.start, 0) == 0)
					{
						const auto modes = AirwayAcoustics::solve(Mouth::airway(SingerMan, gesture));
						const double first = modes.hz[0] / mark.first - 1.0, second = modes.hz[1] / mark.second - 1.0;
						const bool near = std::abs(first) < FAR_FIRST && std::abs(second) < FAR_SECOND;
						std::printf("  %-18s %4.0f %5.0f Hz, %+3.0f %% and %+3.0f %%%s\n", name, modes.hz[0], modes.hz[1], 100.0 * first, 100.0 * second, near ? "" : "  FAR");
						ok &= near;
					}
			return ok;
		}

		using Knobs = std::vector<std::pair<std::string, float>>;
		std::vector<float> sung(int singer, int note, const Knobs &knobs, double lasts = 3.0, const Knobs &then = {})
		{
			RenderScenario s;
			s.durationSeconds = lasts;
			s.parameterOverrides = {{"m1_geom", static_cast<float>(GEOM_VOCAL_TRACT)}, {"m1_exciter", static_cast<float>(ExciterVoice)}, {"m2_geom", 0.0f},
				{std::string("m1_") + vocal::STYLE_ID, static_cast<float>(vocal::Solo)}, {std::string("m1_") + vocal::SINGER_ID, static_cast<float>(singer)},
				{"m1_size", static_cast<float>(vocal::TRACT_LENGTHS[singer])}, {"room_mix", 0.0f}};
			for (const auto &[knob, value] : knobs)
				s.parameterOverrides.push_back({"m1_" + knob, value});
			s.events = {ScenarioEvent::noteOn(0.0, note, 0.8f), ScenarioEvent::noteOff(UP, note)};
			if (!then.empty())
			{
				auto turned = s.parameterOverrides;
				for (const auto &[knob, value] : then)
					turned.push_back({"m1_" + knob, value});
				s.events.push_back(ScenarioEvent::soundChange(TURNED, turned));
			}
			return OfflineRenderer().render(s);
		}

		double level(const std::vector<float> &stereo, double from, double to)
		{
			double sum = 1e-20;
			const auto first = static_cast<std::size_t>(from * RATE) * 2, last = std::min(stereo.size(), static_cast<std::size_t>(to * RATE) * 2);
			for (std::size_t i = first; i < last; ++i)
				sum += stereo[i] * stereo[i];
			return 10.0 * std::log10(sum / static_cast<double>(last - first));
		}

		// Cents from the note, by the best likeness of the flow to itself one period later. The singer alone, without vibrato.
		double cents(int who, double hz, double size)
		{
			auto singer = std::make_unique<Player>(1);
			singer->take(who, breath::FULL, RATE);
			singer->breathe(EndlessBreath);
			singer->shape(AirwayAcoustics::solve(Mouth::airway(who, Vowels::all()[1].gesture)));
			std::vector<double> flow;
			constexpr int WARM = static_cast<int>(RATE);
			for (int n = 0; n < WARM * 3 / 2; ++n)
			{
				if (n % 64 == 0)
					singer->sing(hz, 2.8, 3e-5 * physique::smaller(who) * size, 2e-7, size);
				const double now = singer->sung(1.0, std::min(1.0, n / (VOICE_ATTACK_SECONDS * RATE)));
				if (n >= WARM)
					flow.push_back(now);
			}
			double mean = 0.0;
			for (double x : flow)
				mean += x / static_cast<double>(flow.size());
			double best = 0.9, at = 1e3; // nothing that repeats: no voice
			for (double off = -100.0; off <= 100.0; off += 2.0)
			{
				const double lag = RATE / hz * std::pow(2.0, -off / 1200.0);
				const auto whole = static_cast<std::size_t>(lag);
				const double part = lag - static_cast<double>(whole);
				double cross = 0.0, a = 1e-20, b = 1e-20;
				for (std::size_t i = 0; i + whole + 1 < flow.size(); ++i)
				{
					const double x = flow[i] - mean, y = flow[i + whole] * (1.0 - part) + flow[i + whole + 1] * part - mean;
					cross += x * y;
					a += x * x;
					b += y * y;
				}
				if (const double like = cross / std::sqrt(a * b); like > best)
				{
					best = like;
					at = off;
				}
			}
			return at;
		}

		double brightness(const std::vector<float> &stereo)
		{
			std::vector<double> mono;
			for (auto i = static_cast<std::size_t>(0.8 * RATE); i < static_cast<std::size_t>(1.4 * RATE); ++i)
				mono.push_back(stereo[2 * i]);
			double low = 1e-20, high = 1e-20;
			for (double hz = 100.0; hz < 4000.0; hz += 20.0)
			{
				double re = 0.0, im = 0.0;
				for (std::size_t n = 0; n < mono.size(); ++n)
				{
					const double window = 0.5 - 0.5 * std::cos(2.0 * PI * static_cast<double>(n) / static_cast<double>(mono.size()));
					re += window * mono[n] * std::cos(2.0 * PI * hz * static_cast<double>(n) / RATE);
					im += window * mono[n] * std::sin(2.0 * PI * hz * static_cast<double>(n) / RATE);
				}
				(hz < 2000.0 ? low : high) += re * re + im * im;
			}
			return 10.0 * std::log10(high / low);
		}

		bool ring()
		{
			bool ok = true;
			for (const auto &[singer, note] : {std::pair<int, int>{SingerMan, 52}, {SingerWoman, 64}})
			{
				const auto plain = sung(singer, note, {}), rung = sung(singer, note, {{vocal::RING_ID, 100.0f}});
				const double brighter = brightness(rung) - brightness(plain), louder = level(rung, 0.8, 1.4) - level(plain, 0.8, 1.4);
				std::printf("  ring, %s: %+.1f dB of 2-4 kHz against what lies under, %+.1f dB in all\n", vocal::SINGERS[singer], brighter, louder);
				ok &= brighter > 3.0 && louder > 0.0;
			}
			return ok;
		}

		// The note stays; the larger the folds, the stronger the voice, as they cut more air.
		bool folds()
		{
			bool ok = true;
			for (const auto &[singer, note] : {std::pair<int, int>{SingerMan, 50}, {SingerWoman, 64}})
			{
				double before = -1e3;
				for (float size : {static_cast<float>(vocal::SMALLEST_FOLDS), 1.0f, static_cast<float>(vocal::LARGEST_FOLDS)})
				{
					const auto voice = sung(singer, note, {{vocal::FOLDS_ID, size}});
					const double off = cents(singer, A4_FREQUENCY * std::pow(2.0, (note - A4_MIDI_NOTE) / 12.0), size), loud = level(voice, 0.8, 1.4);
					const bool sings = std::abs(off) < 5.0 && loud > before;
					before = loud;
					std::printf("  folds x%.1f, %s: %+.0f cents, %.1f dB, 2-4 kHz %.1f dB%s\n", size, vocal::SINGERS[singer], off, loud, brightness(voice), sings ? "" : "  DOES NOT SING");
					ok &= sings;
				}
			}
			return ok;
		}

		bool hurried();

		bool fade()
		{
			const auto brief = sung(SingerMan, 52, {}), slow = sung(SingerMan, 52, {{vocal::FADE_ID, 1200.0f}}, 4.0);
			const double held = level(slow, 1.0, 1.4), half = level(slow, UP + 0.45, UP + 0.6) - held, cut = level(brief, UP + 0.45, UP + 0.6) - held, end = level(slow, UP + 1.6, UP + 1.8) - held;
			std::printf("  half a second after the key: %.1f dB with a fade of 1.2 s, %.1f dB with the usual one; %.1f dB once it is over\n", half, cut, end);
			return half > -20.0 && cut < half - 15.0 && end < -40.0 && hurried();
		}

		// Shortened while the voice already dies away: it goes faster from where it is, without a click.
		bool hurried()
		{
			const auto slow = sung(SingerMan, 52, {{vocal::FADE_ID, 2000.0f}}, 4.0), turned = sung(SingerMan, 52, {{vocal::FADE_ID, 2000.0f}}, 4.0, {{vocal::FADE_ID, 300.0f}});
			const auto sharpest = [](const std::vector<float> &stereo, double from, double to)
			{
				double most = 0.0;
				for (auto i = static_cast<std::size_t>(from * RATE); i < static_cast<std::size_t>(to * RATE); ++i)
					most = std::max(most, std::abs(static_cast<double>(stereo[2 * i + 2]) - 2.0 * stereo[2 * i] + stereo[2 * i - 2]));
				return most;
			};
			const double edge = 20.0 * std::log10(sharpest(turned, TURNED, TURNED + 0.4) / sharpest(slow, TURNED - 0.1, TURNED + 0.4));
			const double sooner = level(turned, 2.3, 2.5) - level(slow, 2.3, 2.5);
			std::printf("  fade shortened on its way: sharpest edge %+.1f dB against the slow one, %.1f dB half a second later\n", edge, sooner);
			return edge < 1.0 && sooner < -20.0;
		}
	}

	bool VoiceBodyTest::run()
	{
		const bool named = vowels(), rings = ring(), sizes = folds(), fades = fade();
		return named && rings && sizes && fades;
	}
}
