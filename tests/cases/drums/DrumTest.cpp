// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/drums/DrumTest.h"
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include "core/bodies/Bessel.h"
#include "core/engine/CoreConstants.hpp"
#include "core/drums/DrumConstants.hpp"
#include "core/drums/Drums.h"
#include "core/drums/LoadedHead.h"
#include "core/bodies/MaterialLibrary.h"
#include "core/modules/ParameterRegistry.h"
#include "models/bodies/ExciterType.hpp"
#include "support/stage/ChangeStage.hpp"
#include "support/reference/DrumReference.hpp"
#include "support/render/OfflineRenderer.h"
#include "support/render/PresetSound.h"
#include "support/reference/RoomFinishOverrides.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		constexpr double RATE = 48000.0;
		constexpr int C3 = 48;

		bool check(bool condition, const char *what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what);
			return condition;
		}

		double ratioOf(const LoadedHead &head, int m, int circle)
		{
			for (int i = 0, seen = 0; i < head.count(); ++i)
				if (head.diameters(i) == m && ++seen == circle)
					return head.ratio(i);
			return 0.0;
		}

		std::vector<std::pair<std::string, float>> built(int drum)
		{
			const auto &h = drums::HEADS[drum];
			return {{"m1_geom", 3.0f}, {"m1_exciter", 0.0f}, {"m2_geom", 0.0f}, {"m1_keytrack", 0.0f}, {"m1_drum", static_cast<float>(drum)},
				{"m1_material", static_cast<float>(h.material)}, {"m1_size", static_cast<float>(h.diameter)},
				{"m1_thickness", static_cast<float>(h.thickness)}, {"m1_tension", static_cast<float>(h.tension)},
				{"m1_loss", static_cast<float>(h.loss)}, {"m1_tilt", static_cast<float>(h.tilt)}, {"m1_force", static_cast<float>(h.force)}, {"m1_pos", 0.5f}, {"m1_pickup", static_cast<float>(drums::PICKUP)}, {"m1_hardness", 0.5f},
				{"m1_release", 0.0f}, {"m1_out_mix", 1.0f}, {"m1_key_spread", 0.0f}, {"m1_distance", 0.8f}, {"coup_room", 2.0f}};
		}

		std::vector<double> played(int drum, std::vector<ScenarioEvent> events, double seconds, double harder = 1.0,
								   const std::vector<std::pair<std::string, float>> &pads = {})
		{
			RenderScenario s;
			s.name = "drum";
			s.sampleRate = RATE;
			s.durationSeconds = seconds;
			s.parameterOverrides = built(drum);
			s.parameterOverrides.push_back({"m1_force", static_cast<float>(harder * drums::HEADS[drum].force)});
			s.parameterOverrides.insert(s.parameterOverrides.end(), pads.begin(), pads.end());
			RoomFinishOverrides::appendDeadest(s.parameterOverrides);
			s.events = std::move(events);
			const auto stereo = OfflineRenderer().render(s);
			std::vector<double> mono;
			for (std::size_t i = 0; i + 1 < stereo.size(); i += 2)
				mono.push_back(0.5 * (stereo[i] + stereo[i + 1]));
			return mono;
		}

		std::vector<double> stroke(int drum, int key, double seconds = 1.0)
		{
			return played(drum, {ScenarioEvent::noteOn(0.05, key, 0.8f)}, seconds);
		}

		double energy(const std::vector<double> &x, double from, double to)
		{
			double sum = 0.0;
			for (auto i = static_cast<std::size_t>(from * RATE); i < std::min(x.size(), static_cast<std::size_t>(to * RATE)); ++i)
				sum += x[i] * x[i];
			return sum;
		}

		double tone(const std::vector<double> &x, double hz, double from, double to)
		{
			double re = 0.0, im = 0.0;
			const auto a = static_cast<std::size_t>(from * RATE), b = std::min(x.size(), static_cast<std::size_t>(to * RATE));
			const auto step = std::polar(1.0, 2.0 * PI * hz / RATE);
			std::complex<double> turn = 1.0;
			for (auto i = a; i < b; ++i)
			{
				const double share = static_cast<double>(i - a) / (b - a), w = 4.0 * share * (1.0 - share);
				re += w * x[i] * turn.real();
				im += w * x[i] * turn.imag();
				turn *= step;
			}
			return std::hypot(re, im);
		}

		double peak(const std::vector<double> &x, double low, double high, double from, double to)
		{
			double best = 0.0, at = low;
			for (double hz = low; hz <= high; hz *= 1.005)
				if (const double level = tone(x, hz, from, to); level > best)
				{
					best = level;
					at = hz;
				}
			return at;
		}

		// Of the energy between 200 Hz and 12 kHz, the part above 3 kHz: the clack of a contact too short and too small.
		double clackDb(const std::vector<double> &x)
		{
			double high = 0.0, all = 0.0;
			for (double hz = 200.0; hz < 12000.0; hz *= 1.015)
			{
				const double level = tone(x, hz, 0.045, 0.2) * std::sqrt(hz); // a logarithmic scan of a density per Hz
				all += level * level;
				high += hz > 3000.0 ? level * level : 0.0;
			}
			return 10.0 * std::log10(high / all);
		}

		double centroid(const std::vector<double> &x);

		// A pad plays another stroke, elsewhere, harder, or nothing; the others stay as they were.
		bool pads()
		{
			constexpr int KEY = FIRST_PAD_KEY, TONE = 2, SLAP = 4;
			constexpr double SECONDS = 0.6;
			const auto id = [](int pad, const char *what) { return "m1_" + ParameterRegistry::padId(pad, what); };
			const auto play = [&](int pad, const std::vector<std::pair<std::string, float>> &set) { return played(DrumDjembe, {ScenarioEvent::noteOn(0.05, KEY + pad, 0.8f)}, SECONDS, 1.0, set); };
			const auto apart = [](const std::vector<double> &a, const std::vector<double> &b)
			{
				double most = 0.0;
				for (std::size_t i = 0; i < std::min(a.size(), b.size()); ++i)
					most = std::max(most, std::abs(a[i] - b[i]));
				return most;
			};
			const auto tone = play(TONE, {}), slap = play(SLAP, {});
			bool ok = check(apart(play(TONE, {{id(TONE, PAD_STROKE_ID), static_cast<float>(SLAP + 1)}}), slap) < 1e-9, "a pad plays the stroke it is given");
			ok &= check(apart(play(SLAP, {{id(TONE, PAD_STROKE_ID), static_cast<float>(SLAP + 1)}}), slap) == 0.0, "and the others keep theirs");
			ok &= check(energy(play(TONE, {{id(TONE, PAD_STROKE_ID), static_cast<float>(DrumPad::SILENT)}}), 0.0, SECONDS) < 1e-12, "or none");
			const double middle = centroid(play(TONE, {{id(TONE, PAD_PLACE_ID), -0.6f}})), usual = centroid(tone);
			std::printf("  a tone brought to the middle: %.0f Hz instead of %.0f Hz\n", middle, usual);
			ok &= check(middle < 0.9 * usual, "near the middle, it is lower");
			const double louder = 10.0 * std::log10(energy(play(TONE, {{id(TONE, PAD_FORCE_ID), 2.0f}}), 0.0, SECONDS) / energy(tone, 0.0, SECONDS));
			std::printf("  twice the force: %+.1f dB\n", louder);
			return ok & check(louder > 3.0, "harder, it is louder");
		}

		// What a step asks for lands there, wherever the stroke usually falls.
		bool zones()
		{
			const auto at = [](float zone)
			{
				auto event = ScenarioEvent::sequencerTrigger(0.05, 0, FIRST_PAD_KEY + 2, 0.8f);
				event.touch.strikeZone = zone;
				return centroid(played(DrumDjembe, {event}, 0.6));
			};
			const double middle = at(-0.2f), edge = at(0.7f);
			std::printf("  a step's zone: %.0f Hz near the middle, %.0f Hz near the edge\n", middle, edge);
			return check(middle < 0.9 * edge, "the zone of a step moves the hand of a drum");
		}

		// The blow of a pad: its force and its hardness change the sound itself, its gain only how loud that very sound is; and what
		// rings on the head keeps the level it was given.
		bool blows()
		{
			constexpr int LOW = 0, OPEN = 2, MALLET_EDGE = 9;
			constexpr double SECONDS = 0.7, NEXT = 0.3;
			const std::pair<std::string, float> CLEAN{"coup_level", -30.0f}; // the drum alone: the warmth of the output stage goes with the level
			const auto set = [](int pad, const char *what, float value) { return std::pair<std::string, float>{"m1_" + ParameterRegistry::padId(pad, what), value}; };
			const auto hit = [](int pad, double at = 0.05) { return ScenarioEvent::noteOn(at, FIRST_PAD_KEY + pad, 0.6f); };
			// What is left of `a` once `b` is taken away, dB under `b`.
			const auto left = [](const std::vector<double> &a, const std::vector<double> &b, double scale, double from, double to)
			{
				std::vector<double> rest(a.size());
				for (std::size_t i = 0; i < a.size(); ++i)
					rest[i] = a[i] - scale * b[i];
				return 10.0 * std::log10(energy(rest, from, to) / (scale * scale * energy(b, from, to)) + 1e-30);
			};
			bool ok = true;
			const struct { int drum, pad; } HEADS[] = {{DrumZones, MALLET_EDGE}, {DrumDjembe, OPEN}, {DrumTabla, OPEN}, {DrumDaf, OPEN}};
			for (const auto &h : HEADS)
			{
				const char *name = drums::HEADS[h.drum].name;
				const auto play = [&](std::vector<std::pair<std::string, float>> with)
				{
					with.push_back(CLEAN);
					return played(h.drum, {hit(h.pad)}, SECONDS, 1.0, with);
				};
				const auto usual = play({}), softer = play({set(h.pad, PAD_HARDNESS_ID, -1.0f)}), firmer = play({set(h.pad, PAD_HARDNESS_ID, 1.0f)});
				std::printf("  %s: centre %.0f Hz with the softest hand, %.0f as built, %.0f with the hardest\n", name, centroid(softer), centroid(usual), centroid(firmer));
				ok &= check(centroid(softer) < 0.97 * centroid(usual) && centroid(firmer) > 1.02 * centroid(usual), "a pad has its own hardness");
				const auto quiet = play({set(h.pad, PAD_GAIN_ID, -12.0f)});
				const double other = left(quiet, usual, std::pow(10.0, -12.0 / 20.0), 0.0, SECONDS);
				std::printf("  %s: 12 dB quieter in the mix, %.0f dB of it is another sound\n", name, other);
				ok &= check(other < -60.0, "its gain leaves the stroke as it is");
				const auto strong = play({set(h.pad, PAD_FORCE_ID, 2.0f)});
				const double louder = std::sqrt(energy(strong, 0.0, SECONDS) / energy(usual, 0.0, SECONDS)), changed = left(strong, usual, louder, 0.0, SECONDS);
				std::printf("  %s: twice the force, %+.1f dB, %.0f dB of it is another sound\n", name, 20.0 * std::log10(louder), changed);
				ok &= check(louder > 1.4 && changed > -30.0, "its force changes the sound too");
			}

			// Whatever plays the head, the gain is that of the mix. A bow is chaotic: its level is compared.
			for (const int exciter : {static_cast<int>(ExciterPluck), static_cast<int>(ExciterBow), static_cast<int>(ExciterShake)})
			{
				const auto play = [&](float gain) { return played(DrumZones, {hit(OPEN)}, SECONDS, 1.0, {CLEAN, {"m1_exciter", static_cast<float>(exciter)}, set(OPEN, PAD_GAIN_ID, gain)}); };
				const auto usual = play(0.0f), quiet = play(-12.0f);
				const double level = 10.0 * std::log10(energy(quiet, 0.0, SECONDS) / energy(usual, 0.0, SECONDS));
				std::printf("  another exciter (%d) on that head: %+.1f dB for a pad 12 dB lower\n", exciter, level);
				ok &= check(energy(usual, 0.0, SECONDS) > 0.0 && std::abs(level + 12.0) < 0.5, "a pad that is plucked, bowed or shaken has its gain too");
			}

			// A step that has a hardness of its own keeps it, between the limits the pad gives.
			const auto step = [&](float asked, float pad)
			{
				auto event = ScenarioEvent::sequencerTrigger(0.05, 0, FIRST_PAD_KEY + OPEN, 0.8f);
				event.touch.hardness = asked;
				return centroid(played(DrumZones, {event}, SECONDS, 1.0, {CLEAN, set(OPEN, PAD_HARDNESS_ID, pad)}));
			};
			std::printf("  a step at 20 %% then 100 %% of the hardness: %.0f and %.0f Hz as built, %.0f and %.0f Hz on a pad set softer\n", step(0.2f, 0.0f), step(1.0f, 0.0f), step(0.2f, -0.8f), step(1.0f, -0.8f));
			ok &= check(step(0.2f, 0.0f) < step(1.0f, 0.0f) && step(1.0f, -0.8f) < step(1.0f, 0.0f), "a step plays its own hardness, on the pad as it is set");

			// Two pads far apart in the mix, in a tight roll: nothing jumps higher than the loud one alone does.
			std::vector<ScenarioEvent> roll, loud;
			for (int i = 0; i < 8; ++i)
			{
				roll.push_back(hit(i % 2 == 0 ? LOW : OPEN, 0.05 + 0.06 * i));
				if (i % 2 == 0)
					loud.push_back(roll.back());
			}
			const std::vector<std::pair<std::string, float>> far{CLEAN, set(LOW, PAD_GAIN_ID, 24.0f), set(OPEN, PAD_GAIN_ID, -24.0f)};
			const auto steepest = [](const std::vector<double> &x)
			{
				double most = 0.0;
				for (std::size_t i = 1; i < x.size(); ++i)
					most = std::max(most, std::abs(x[i] - x[i - 1]));
				return most;
			};
			for (const int drum : {static_cast<int>(DrumZones), static_cast<int>(DrumDjembe)})
			{
				const double more = 20.0 * std::log10(steepest(played(drum, roll, SECONDS, 1.0, far)) / steepest(played(drum, loud, SECONDS, 1.0, far)));
				std::printf("  %s: pads 48 dB apart in a roll, the wave moves %+.1f dB from the loud one alone\n", drums::HEADS[drum].name, more);
				ok &= check(more < 3.0, "no click between a loud pad and a quiet one");
			}

			// A pad set low, or high, struck on a bass that rings: the bass goes on, neither cut nor louder than when the pad is as built.
			for (int drum : {static_cast<int>(DrumZones), static_cast<int>(DrumDjembe), static_cast<int>(DrumDaf)})
			{
				const auto bass = played(drum, {hit(LOW)}, SECONDS);
				const auto low = played(drum, {hit(LOW), hit(OPEN, NEXT)}, SECONDS, 1.0, {set(OPEN, PAD_GAIN_ID, -24.0f)});
				const double hz = peak(bass, 50.0, 400.0, 0.1, 0.3), kept = tone(low, hz, NEXT + 0.05, SECONDS) / tone(bass, hz, NEXT + 0.05, SECONDS);
				double before = 0.0, after = 0.0;
				for (std::size_t i = 1; i < low.size(); ++i)
					if (const double t = static_cast<double>(i) / RATE; t > 0.05 && t < NEXT + 0.1)
						(t < NEXT ? before : after) = std::max(t < NEXT ? before : after, std::abs(low[i] - low[i - 1]));
				std::printf("  %s: under a pad 24 dB lower, the bass at %.0f Hz keeps %+.1f dB; the wave moves %+.1f dB from the bass's own attack\n", drums::HEADS[drum].name, hz, 20.0 * std::log10(kept), 20.0 * std::log10(after / before));
				ok &= check(kept > 0.3 && kept < 1.3, "what rings keeps its level");
				ok &= check(after < before, "a quiet pad is no click on it");
			}

			// Snares answer the air of the head: they are heard with it, whatever the level of the pad. Strands that bounce never do so
			// twice alike, to the sample: how much and how bright they rattle is compared, not the wave.
			constexpr double SOON = 0.13;
			const auto snare = [&](const std::vector<ScenarioEvent> &events, float gain, float strainer = 1.0f)
			{
				return played(DrumZones, events, SECONDS, 1.0, {CLEAN, {"m1_material", 8.0f}, {"m1_size", 0.356f}, {"m1_thickness", 0.000076f}, {"m1_tension", 3000.0f}, {"m1_force", 6.0f}, {"m1_hardness", 0.85f},
					{"m1_snares", strainer}, set(OPEN, PAD_GAIN_ID, gain)});
			};
			const std::vector<ScenarioEvent> once{hit(OPEN)}, twice{hit(LOW), hit(OPEN, SOON)};
			const auto rattle = snare(once, 0.0f), bare = snare(once, 0.0f, 0.0f);
			ok &= check(clackDb(rattle) > clackDb(bare) + 6.0, "the snares are heard");
			std::printf("  snares: %+.1f dB with them, %+.1f dB above 3 kHz\n", 10.0 * std::log10(energy(rattle, 0.0, SECONDS) / energy(bare, 0.0, SECONDS)), clackDb(rattle) - clackDb(bare));
			for (const float gain : {-12.0f, -6.0f, 6.0f})
			{
				const auto other = snare(once, gain);
				const double level = 10.0 * std::log10(energy(other, 0.0, SECONDS) / energy(rattle, 0.0, SECONDS)) - gain, bright = clackDb(other) - clackDb(rattle);
				std::printf("  snares, %+.0f dB in the mix: %+.1f dB from it, %+.1f dB above 3 kHz\n", gain, level, bright);
				ok &= check(std::abs(level) < 0.5 && std::abs(bright) < 2.5, "they rattle as much, whatever the gain of the pad");
			}
			// A loud stroke, then a pad 24 dB lower: its snares do not rattle at the scale of the quiet one.
			const auto alone = snare({hit(LOW)}, 0.0f), low = snare(twice, -24.0f), usual = snare(twice, 0.0f);
			const auto from = [&](const std::vector<double> &x) { return energy(x, SOON, SOON + 0.1); };
			const double wanted = from(alone) + std::pow(10.0, -24.0 / 10.0) * from(usual), extra = 10.0 * std::log10(from(low) / wanted);
			std::printf("  a loud stroke, then a pad 24 dB lower: %+.1f dB from the one and the other, the second alone %+.1f dB from the first\n", extra, 10.0 * std::log10(from(usual) / from(alone)) - 24.0);
			ok &= check(std::abs(extra) < 3.0, "a quiet pad does not raise the snares of the stroke before");

			// Turned while the stroke rings, its blow is for the next one.
			auto sound = ParameterRegistry::defaults();
			for (const auto &[id, value] : built(DrumDjembe))
				sound.values[id] = value;
			const auto blow = ChangeStage::with(sound, {set(OPEN, PAD_GAIN_ID, 12.0f), set(OPEN, PAD_FORCE_ID, 0.3f), set(OPEN, PAD_HARDNESS_ID, 1.0f)});
			const auto still = ChangeStage::play(sound, {}, 0.1, 0.01, 0.5, {{FIRST_PAD_KEY + OPEN}}), turned = ChangeStage::play(sound, {blow}, 0.1, 0.01, 0.5, {{FIRST_PAD_KEY + OPEN}});
			double apart = 0.0;
			for (std::size_t i = 0; i < still.size(); ++i)
				apart = std::max(apart, static_cast<double>(std::abs(still[i] - turned[i])));
			std::printf("  a stroke that rings while its pad is set: %.0f dB from what it was\n", ChangeStage::decibels(apart) - ChangeStage::peak(still, 0.0, 0.5));
			ok &= check(ChangeStage::decibels(apart) < ChangeStage::peak(still, 0.0, 0.5) - 60.0, "it goes on as it was struck");

			// Another octave plays the same pads; keys that are notes play none.
			const auto octave = played(DrumDjembe, {ScenarioEvent::noteOn(0.05, C3 + 12 + OPEN, 0.6f)}, SECONDS, 1.0, {set(OPEN, PAD_GAIN_ID, -12.0f), CLEAN});
			ok &= check(left(octave, played(DrumDjembe, {hit(OPEN)}, SECONDS, 1.0, {CLEAN}), std::pow(10.0, -12.0 / 20.0), 0.0, SECONDS) < -60.0, "the other octaves play the pad as it is set");
			const auto note = [&](float gain) { return played(DrumDjembe, {hit(OPEN)}, SECONDS, 1.0, {{"m1_keytrack", 1.0f}, set(OPEN, PAD_GAIN_ID, gain), set(OPEN, PAD_HARDNESS_ID, gain / 24.0f)}); };
			return ok & check(note(0.0f) == note(-24.0f), "with keys that are notes, a pad changes nothing");
		}

		bool hands()
		{
			constexpr double CLACK_LIMIT_DB = -12.0, HARDER = 3.0;
			const struct { int drum, key; } SHARP[] = {{DrumDjembe, 4}, {DrumDjembe, 7}, {DrumDarbouka, 2}, {DrumDarbouka, 4}, {DrumDarbouka, 7}};
			bool ok = true;
			for (const auto &s : SHARP)
			{
				const double db = clackDb(stroke(s.drum, C3 + s.key));
				std::printf("  %s, %s: %.1f dB above 3 kHz\n", drums::HEADS[s.drum].name, Drums::strokeAt(s.drum, s.key).name, db);
				ok &= check(db < CLACK_LIMIT_DB, "a slap is skin, not a click");
			}
			const auto open = [](double harder) { return played(DrumDjembe, {ScenarioEvent::noteOn(0.05, C3 + 2, 0.8f)}, 1.0, harder); };
			const auto soft = open(1.0), hard = open(HARDER);
			const double gained = 10.0 * std::log10(energy(hard, 0.05, 0.5) / energy(soft, 0.05, 0.5)), brighter = centroid(hard) / centroid(soft);
			std::printf("  tone struck %.0f times harder: %.1f dB louder, centre x %.2f\n", HARDER, gained, brighter);
			return ok & check(gained > 6.0 && brighter < 1.2, "a harder hand gives more body, not more clack");
		}

		// Energy-weighted mean frequency, in a coarse logarithmic scan.
		double centroid(const std::vector<double> &x)
		{
			double sum = 0.0, mean = 0.0;
			for (double hz = 40.0; hz < 6000.0; hz *= 1.03)
			{
				const double level = tone(x, hz, 0.05, 0.35);
				sum += level * level;
				mean += level * level * std::log(hz);
			}
			return std::exp(mean / sum);
		}

		// Recorded basses lose 40 to 50 dB a second on a djembe, 45 to 100 on a goblet drum.
		bool basses()
		{
			const struct { int drum; double quickest, slowest; } BASSES[] = {{DrumDjembe, 55.0, 33.0}, {DrumDarbouka, 100.0, 45.0}};
			bool ok = true;
			for (const auto &b : BASSES)
			{
				const auto x = stroke(b.drum, C3);
				const double hz = peak(x, 50.0, 150.0, 0.1, 0.4);
				const double fall = 20.0 * std::log10(tone(x, hz, 0.15, 0.25) / tone(x, hz, 0.35, 0.45)) / 0.2;
				std::printf("  %s: the bass falls by %.0f dB a second\n", drums::HEADS[b.drum].name, fall);
				ok &= check(fall > b.slowest && fall < b.quickest, "the bass lasts as long as a recorded one");
			}
			return ok;
		}

		// One head for every stroke: a slap lands on a bass that rings and leaves it ringing, even when its hand stays a while.
		bool oneHead()
		{
			constexpr double HIT = 0.3, MOST_LOST_DB = 10.0;
			const struct { int drum, key; } SECONDS[] = {{DrumDjembe, 4}, {DrumDjembe, 7}, {DrumDjembe, 10}, {DrumDarbouka, 2}, {DrumDarbouka, 11}};
			const auto tapped = [](int key, double at) { return std::vector<ScenarioEvent>{ScenarioEvent::noteOn(at, key, 0.8f), ScenarioEvent::noteOff(at + 0.05, key)}; };
			bool ok = true;
			for (const auto &s : SECONDS)
			{
				auto events = tapped(C3, 0.05);
				const auto bass = played(s.drum, events, 1.0);
				for (const auto &e : tapped(C3 + s.key, HIT))
					events.push_back(e);
				const auto both = played(s.drum, events, 1.0);
				const double hz = peak(bass, 50.0, 150.0, 0.1, 0.4);
				const double kept = 20.0 * std::log10(tone(both, hz, 0.5, 0.8) / tone(bass, hz, 0.5, 0.8));
				std::printf("  %s, bass then %s: the bass at %+.1f dB\n", drums::HEADS[s.drum].name, Drums::strokeAt(s.drum, s.key).name, kept);
				ok &= check(kept > -MOST_LOST_DB, "a second stroke leaves the bass ringing");
			}
			return ok;
		}

		// Without a window, which would fade the attack in: the recordings were measured so.
		double bandPower(const std::vector<float> &out, double from, double seconds, double low, double high)
		{
			const int first = static_cast<int>(from * RATE), length = static_cast<int>(seconds * RATE);
			double power = 0.0;
			for (int bin = static_cast<int>(std::ceil(low * seconds)); bin < high * seconds; ++bin)
			{
				const double turn = 2.0 * std::cos(2.0 * PI * bin / length);
				double last = 0.0, older = 0.0;
				for (int i = first; i < first + length; ++i)
				{
					const double next = 0.5 * (out[2 * i] + out[2 * i + 1]) + turn * last - older;
					older = last;
					last = next;
				}
				power += last * last + older * older - turn * last * older;
			}
			return power;
		}

		// A slack head's ripples do not carry: what the first milliseconds of a daf stroke hold between 1.2 and 4.8 kHz
		// rasped, louder than the body. A finger may tap, it stays under the drum.
		bool dafAttack()
		{
			constexpr double LOUDEST_DB = -1.0;
			bool ok = true;
			for (int key : {0, 2, 8})
			{
				RenderScenario s;
				s.sampleRate = RATE;
				s.durationSeconds = 0.3;
				s.parameterOverrides = PresetSound::load("Daf");
				s.events = {ScenarioEvent::noteOn(0.05, C3 + key, 0.8f)};
				const auto out = OfflineRenderer().render(s);
				const double db = 10.0 * std::log10(bandPower(out, 0.045, 0.02, 1200.0, 4800.0) / bandPower(out, 0.045, 0.02, 50.0, 1200.0));
				std::printf("  Daf, %s: %.1f dB at 1.2-4.8 kHz in its first 20 ms\n", Drums::strokeAt(DrumDaf, key).name, db);
				ok &= check(db < LOUDEST_DB, "the daf thuds, it does not rasp");
			}
			return ok;
		}

		// The broad shape only, against recorded drums whose sizes and tensions are unknown: neither filtered nor thin. The
		// limits are wide on purpose; a stroke is never tuned to them.
		bool recordings()
		{
			constexpr int BRIGHT = 4;
			constexpr double WIDEST_DB = 18.0, THINNEST_DB = 16.0;
			constexpr float QUIET_DB = -12.0f;
			bool ok = true, full = true;
			for (const auto &r : DRUM_REFERENCES)
			{
				RenderScenario s;
				s.sampleRate = RATE;
				s.durationSeconds = 0.4;
				s.parameterOverrides = PresetSound::load(r.preset);
				s.parameterOverrides.emplace_back("coup_level", QUIET_DB); // the drum, not what the output stage adds to it
				s.events = {ScenarioEvent::noteOn(0.05, r.key, 0.8f)};
				const auto out = OfflineRenderer().render(s);
				double level[DrumReference::BANDS], whole = 0.0, distance = 0.0;
				for (int b = 0; b < DrumReference::BANDS; ++b)
				{
					level[b] = bandPower(out, 0.045, 0.3, DrumReference::EDGES_HZ[b], DrumReference::EDGES_HZ[b + 1]);
					whole += level[b];
				}
				std::printf("  %-9s %-8s against recordings, dB per band:", r.preset, r.stroke);
				for (int b = 0; b < DrumReference::BANDS; ++b)
				{
					const double apart = 10.0 * std::log10(level[b] / whole) - r.db[b];
					std::printf(" %+.0f", apart);
					distance += b >= BRIGHT ? apart * apart / (DrumReference::BANDS - BRIGHT) : 0.0;
				}
				std::printf(", %.1f above 1.2 kHz\n", std::sqrt(distance));
				ok &= std::sqrt(distance) < WIDEST_DB;
				full &= 10.0 * std::log10(level[0] / whole) - r.db[0] > -THINNEST_DB;
			}
			ok = check(ok, "the strokes are bright, as real ones are");
			return ok & check(full, "every stroke, even at the rim, moves the whole drum");
		}

		bool modes()
		{
			const DrumHead bareHead{"Bare"};
			const LoadedHead bare(bareHead);
			const double zeros[][3] = {{0, 1, 2.4048}, {1, 1, 3.8317}, {2, 1, 5.1356}, {0, 2, 5.5201}, {3, 1, 6.3802}, {1, 2, 7.0156}, {0, 3, 8.6537}};
			double worst = 0.0;
			for (const auto &z : zeros)
				worst = std::max(worst, std::abs(ratioOf(bare, static_cast<int>(z[0]), static_cast<int>(z[1])) * bare.lowest() / z[2] - 1.0));
			std::printf("  bare head, worst error against the Bessel zeros: %.2e\n", worst);
			bool ok = check(worst < 1e-3, "an unloaded head is the ideal membrane");
			double residue = 0.0;
			for (int i = 0; i < bare.count(); ++i)
				residue = std::max(residue, std::abs(Bessel::firstKind(bare.diameters(i), bare.ratio(i) * bare.lowest())));
			std::printf("  %d modes, first at k = %.4f, largest J_m(k) %.1e\n", bare.count(), bare.lowest(), residue);
			ok &= check(bare.count() == DRUM_MODE_CAPACITY && std::abs(bare.lowest() / 2.4048 - 1.0) < 1e-3 && residue < 1e-3, "to its last mode, with none invented");

			// Table I of arXiv:0809.1320, the experimental column, against the first overtone.
			const double tabla[][3] = {{0, 1, 1.03}, {1, 1, 2.00}, {2, 1, 3.00}, {0, 2, 3.00}, {3, 1, 4.00}, {1, 2, 4.00}, {0, 3, 5.04}, {4, 1, 5.03}, {2, 2, 5.08}};
			DrumHead solvedOnly = drums::HEADS[DrumTabla];
			solvedOnly.measuredCount = 0;
			const LoadedHead dayan(solvedOnly);
			const double unit = ratioOf(dayan, 1, 1) / 2.0;
			worst = 0.0;
			for (const auto &t : tabla)
			{
				const double r = ratioOf(dayan, static_cast<int>(t[0]), static_cast<int>(t[1])) / unit;
				std::printf("  dayan (%.0f,%.0f): %.3f, measured %.2f\n", t[0], t[1], r, t[2]);
				worst = std::max(worst, std::abs(r / t[2] - 1.0));
			}
			return ok & check(worst < 0.07, "the dayan's load alone explains its harmonic modes (7 %)");
		}
	}

	bool DrumTest::run()
	{
		bool ok = modes();
		ok &= hands();
		ok &= pads();
		ok &= blows();
		ok &= zones();
		ok &= basses();
		ok &= recordings();
		ok &= oneHead();
		ok &= dafAttack();
		for (int drum = DrumTabla; drum < DrumCount; ++drum)
		{
			double loudest = 0.0, softest = 1e9, total = 0.0;
			for (int key = 0; key < drums::STROKES; ++key)
			{
				if (!Drums::strokeAt(drum, key).plays())
					continue;
				const auto x = stroke(drum, C3 + key);
				double top = 0.0;
				for (double v : x)
					top = std::max(top, std::abs(v));
				const double e = energy(x, 0.05, 1.0);
				std::printf("  %-9s %-24s peak %6.1f dB, centre %5.0f Hz, half gone at 0.3 s: %5.1f dB\n", drums::HEADS[drum].name,
							Drums::strokeAt(drum, key).name, 20.0 * std::log10(top), centroid(x), 10.0 * std::log10(energy(x, 0.35, 0.45) / energy(x, 0.05, 0.15) + 1e-12));
				loudest = std::max(loudest, top);
				softest = std::min(softest, top);
				total += e;
			}
			ok &= check(std::isfinite(total) && softest > 1e-4, "every stroke of the drum sounds");
			ok &= check(loudest < OUTPUT_COMPRESSOR_THRESHOLD, "no stroke reaches the compressor");
		}

		ok &= check(energy(stroke(DrumTabla, C3), 0.0, 1.0) < 1e-12, "the tabla leaves the bayan's keys silent");
		const auto low = stroke(DrumDjembe, 38), high = stroke(DrumDjembe, 74);
		double difference = 0.0;
		for (std::size_t i = 0; i < low.size(); ++i)
			difference = std::max(difference, std::abs(low[i] - high[i]));
		ok &= check(difference < 1e-9, "a stroke is the same in every octave");

		const double bass = centroid(stroke(DrumDjembe, C3)), open = centroid(stroke(DrumDjembe, C3 + 2)), slap = centroid(stroke(DrumDjembe, C3 + 4));
		std::printf("  djembe centres: bass %.0f, tone %.0f, slap %.0f Hz\n", bass, open, slap);
		ok &= check(bass < 0.6 * open && open < 0.85 * slap, "djembe: the bass is the air, the tone the head, the slap its overtones");
		const double pitch = peak(stroke(DrumDjembe, C3 + 2), 200.0, 600.0, 0.06, 0.35);
		std::printf("  djembe tone at %.0f Hz\n", pitch);
		ok &= check(pitch > 343.0 && pitch < 401.0, "the djembe's tone is where it was measured (343-401 Hz)");

		// Once the hand has settled, each Ge sounds its own bend above the same head.
		const auto settled = [](int key) { return peak(stroke(DrumBayan, C3 + key), 60.0, 150.0, 0.65, 1.0); };
		const double plain = settled(0), slid = settled(1);
		const double wanted = std::exp2((Drums::strokeAt(DrumBayan, 1).bend - Drums::strokeAt(DrumBayan, 0).bend) / SEMITONES_PER_OCTAVE);
		std::printf("  bayan: Ge settles at %.1f Hz, sliding up at %.1f Hz (ratio %.3f, asked %.3f)\n", plain, slid, slid / plain, wanted);
		ok &= check(std::abs(slid / plain / wanted - 1.0) < 0.02, "the heel of the hand raises the bayan");

		// A closed stroke chokes what rings on the same head.
		const auto rings = played(DrumTabla, {ScenarioEvent::noteOn(0.05, C3 + 5, 0.8f), ScenarioEvent::noteOff(0.1, C3 + 5)}, 1.2);
		const auto choked = played(DrumTabla, {ScenarioEvent::noteOn(0.05, C3 + 5, 0.8f), ScenarioEvent::noteOff(0.1, C3 + 5), ScenarioEvent::noteOn(0.3, C3 + 6, 0.05f)}, 1.2);
		ok &= check(energy(choked, 0.4, 0.6) < 0.1 * energy(rings, 0.4, 0.6), "a closed stroke stops the ringing head");

		// The hand that stays holds the head under it, and the rest of it is still heard: a Ke is a thud, not a click.
		const auto thud = stroke(DrumBayan, C3 + 3), ringing = stroke(DrumBayan, C3);
		const double left = 10.0 * std::log10(energy(thud, 0.0, 0.1) / energy(ringing, 0.0, 0.1)), gone = 10.0 * std::log10(energy(thud, 0.3, 0.4) / energy(thud, 0.0, 0.1));
		std::printf("  bayan: Ke %.1f dB from Ge in its first tenth of a second, %.1f dB two tenths later\n", left, gone);
		ok &= check(left > -12.0 && gone < -12.0, "a Ke is heard, and short");

		// On a step four letters are left: no two strokes are written alike.
		bool distinct = true;
		for (int drum = DrumZones; drum < DrumCount; ++drum)
			for (int a = 0; a < drums::STROKES; ++a)
			{
				const auto one = Drums::padStroke(drum, {}, a);
				distinct &= one.plays() == (*one.brief != 0) && std::strlen(one.brief) <= 4;
				for (int b = 0; b < a; ++b)
				{
					const auto other = Drums::padStroke(drum, {}, b);
					const auto same = [](const DrumStroke &s) { return std::string(s.name).substr(0, std::string(s.name).find(" (")); };
					distinct &= !one.plays() || !other.plays() || (same(one) == same(other)) == (std::strcmp(one.brief, other.brief) == 0);
				}
			}
		ok &= check(distinct, "on a step, each stroke of a drum has its own short name");
		return ok;
	}
}
