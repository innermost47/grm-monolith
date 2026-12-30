// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/feel/FeelEarTest.h"
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdio>
#include <functional>
#include <memory>
#include <random>
#include <tuple>
#include <utility>
#include <vector>
#include "core/feel/AttackField.h"
#include "support/measure/AllocationTracker.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		constexpr double SECONDS = 6.0, TURN = 2.0 * PI;
		using Sound = std::vector<float>;
		using Times = std::vector<double>;

		bool check(bool passed, const char *what)
		{
			if (!passed)
				std::printf("    FAILED: %s\n", what);
			return passed;
		}

		struct Pluck
		{
			double at, pitch, force, ringing;
		};
		struct Stroke
		{
			double at;
			float strength;
		};
		struct Hearing
		{
			std::vector<Stroke> strokes;
			std::vector<float> levels, colours;
			std::size_t allocations = 0;
		};

		// A string: its high partials fade first, a pick adds a short noise.
		Sound strings(const std::vector<Pluck> &plucks, double rate = DEFAULT_SAMPLE_RATE)
		{
			Sound out(static_cast<std::size_t>(SECONDS * rate));
			std::mt19937 dice(1);
			std::normal_distribution<double> noise;
			for (const auto &p : plucks)
			{
				const int from = static_cast<int>(p.at * rate), end = static_cast<int>(out.size());
				for (int h = 1; h <= 10 && p.pitch * h < 9000.0; ++h)
				{
					const double force = 0.6 * p.force * std::pow(0.6, h - 1), ringing = p.ringing / (1.0 + 0.25 * (h - 1));
					const double turn = TURN * p.pitch * h * (1.0 + 4.0e-5 * h * h) / rate;
					const std::complex<double> step = std::polar(std::exp(-1.0 / (ringing * rate)), turn);
					const double onset = std::exp(-1.0 / (0.003 * rate));
					auto wave = std::polar(force, 1.3 * h);
					double rest = 1.0;
					for (int i = from; i < std::min(end, from + static_cast<int>(6.0 * ringing * rate)); ++i, wave *= step, rest *= onset)
						out[i] += static_cast<float>(wave.imag() * (1.0 - rest));
				}
				for (int i = from; i < std::min(end, from + static_cast<int>(0.01 * rate)); ++i)
					out[i] += static_cast<float>(0.05 * p.force * noise(dice) * std::exp(-(i - from) / (0.003 * rate)));
			}
			return out;
		}

		Sound made(const std::function<double(double)> &wave)
		{
			Sound out(static_cast<std::size_t>(SECONDS * DEFAULT_SAMPLE_RATE));
			for (std::size_t i = 0; i < out.size(); ++i)
				out[i] = static_cast<float>(wave(static_cast<double>(i) / DEFAULT_SAMPLE_RATE));
			return out;
		}

		// Through the same door as the engine: sample by sample, in blocks, the transport rolling.
		Hearing listen(const Sound &sound, double rate = DEFAULT_SAMPLE_RATE, int block = 128, float side = 1.0f, FeelInput setting = {})
		{
			auto field = std::make_unique<AttackField>();
			field->calibrate(0, setting);
			TransportState transport;
			transport.playing = true;
			Hearing heard;
			heard.strokes.reserve(256);
			heard.levels.reserve(sound.size() / block + 1);
			heard.colours.reserve(sound.size() / block + 1);
			AllocationTracker::begin();
			double last = -1.0;
			for (int from = 0; from < static_cast<int>(sound.size()); from += block)
			{
				const int count = std::min(block, static_cast<int>(sound.size()) - from);
				transport.ppq = from / rate * 2.0;
				field->begin(transport, rate);
				for (int i = 0; i < count; ++i)
				{
					const double now = sound[from + i];
					field->collect(0, {now, side * now});
					field->hear(i);
				}
				field->advance(count);
				const auto &hand = field->gesture();
				if (hand.start != last && hand.start >= 0.0)
					heard.strokes.push_back({hand.start, hand.strength});
				else if (!heard.strokes.empty())
					heard.strokes.back().strength = hand.strength;
				last = hand.start;
				heard.levels.push_back(field->energy());
				heard.colours.push_back(field->colour(0));
			}
			heard.allocations = AllocationTracker::end();
			return heard;
		}

		Times every(double from, double step)
		{
			Times out;
			for (double t = from; t < SECONDS - 0.3; t += step)
				out.push_back(t);
			return out;
		}

		struct Score
		{
			int caught = 0, invented = 0;
		};
		Score judge(const char *name, const Hearing &heard, const Times &played)
		{
			std::vector<bool> used(heard.strokes.size());
			Score score;
			for (double t : played)
				for (std::size_t k = 0; k < used.size(); ++k)
					if (!used[k] && heard.strokes[k].at > t - 0.012 && heard.strokes[k].at < t + 0.05)
					{
						used[k] = true;
						++score.caught;
						break;
					}
			score.invented = static_cast<int>(used.size()) - score.caught;
			std::printf("    %-30s %2d of %2d notes, %d invented\n", name, score.caught, static_cast<int>(played.size()), score.invented);
			return score;
		}

		double saw(double t, double cutoff)
		{
			double sum = 0.0;
			for (int h = 1; h <= 30; ++h)
				sum += std::sin(TURN * 110.0 * h * t) / h / std::sqrt(1.0 + std::pow(110.0 * h / cutoff, 4.0));
			return sum;
		}

		bool strokesOfEveryPlayer()
		{
			constexpr double TUNE[] = {392.0, 440.0, 523.3, 440.0, 349.2, 392.0, 293.7, 329.6};
			const auto low = every(0.2, 4.0 / 3.0), high = every(0.37, 1.0 / 3.0);
			std::vector<Pluck> drone, muted, tune;
			for (double t : low)
				for (const auto &[pitch, force] : {std::pair{65.4, 0.45}, std::pair{98.1, 0.3}})
				{
					drone.push_back({t, pitch, force, 3.0});
					muted.push_back({t, pitch, force, 0.08});
				}
			for (std::size_t k = 0; k < high.size(); ++k)
				tune.push_back({high[k], TUNE[k % 8], 0.25, 0.5});
			const auto both = [&](auto notes) { notes.insert(notes.end(), tune.begin(), tune.end()); return listen(strings(notes)); };
			Times all = low;
			all.insert(all.end(), high.begin(), high.end());
			std::sort(all.begin(), all.end());
			const int notes = static_cast<int>(all.size());

			bool ok = true;
			const auto exact = [&](const char *name, const Hearing &heard, const Times &played, const char *say)
			{
				const auto score = judge(name, heard, played);
				ok &= check(score.caught == static_cast<int>(played.size()) && score.invented == 0, say);
			};
			exact("melody", listen(strings(tune)), high, "a melody alone is heard note by note");
			exact("ringing drone", listen(strings(drone)), low, "a drone left ringing is only heard when it is plucked");
			exact("palm mute and melody", both(muted), all, "muted lows and a melody are all heard");
			const auto over = both(drone);
			const auto score = judge("ringing drone and melody", over, all);
			ok &= check(score.caught >= notes * 4 / 5 && score.invented == 0, "a ringing drone no longer hides the melody above it");

			Sound line(static_cast<std::size_t>(SECONDS * DEFAULT_SAMPLE_RATE));
			const auto beats = every(0.2, 0.25);
			for (std::size_t k = 0; k < beats.size(); ++k)
			{
				const auto one = strings({{beats[k], k % 2 ? 110.0 : 98.0, 0.4, 2.0}});
				for (std::size_t i = 0; i < line.size(); ++i)
					line[i] += one[i] * static_cast<float>(std::exp(-std::max(0.0, i / DEFAULT_SAMPLE_RATE - beats[k] - 0.24) / 0.01));
			}
			exact("bass line", listen(line), beats, "each fretted note of a bass line is heard");
			ok &= check(judge("doubled strings ringing", listen(strings({{0.1, 196.2, 0.3, 5.0}, {0.1, 197.5, 0.3, 5.0}, {0.1, 65.4, 0.4, 5.0}})), {0.1}).invented <= 1,
				"strings that beat together are not plucked again");

			// They enter once, then only swell.
			std::mt19937 dice(4);
			std::normal_distribution<double> breath;
			const auto voice = listen(made([](double t)
			{
				const double phase = 440.0 * t + 0.9 * std::sin(TURN * 5.5 * t);
				double sum = 0.0;
				for (int h = 1; h < 7; ++h)
					sum += std::sin(TURN * h * phase) / h;
				return std::min(1.0, 4.0 * t) * 0.25 * (0.6 + 0.4 * std::sin(TURN * 0.4 * t)) * sum;
			}));
			const auto flute = listen(made([&](double t)
			{
				return std::min(1.0, 6.0 * t) * (0.25 * (std::sin(TURN * 587.0 * t) + 0.4 * std::sin(TURN * 1174.0 * t)) + 0.02 * breath(dice));
			}));
			const auto tremolo = listen(made([](double t) { return std::min(1.0, 3.0 * t) * 0.3 * (1.0 + 0.5 * std::sin(TURN * 6.0 * t)) * std::sin(TURN * 220.0 * t); }));
			ok &= check(judge("voice, vibrato and swells", voice, {}).invented <= 1 && judge("flute and its breath", flute, {}).invented <= 1 &&
				judge("organ tremolo", tremolo, {}).invented <= 1, "a held sound strikes nothing after its entrance");
			const auto [low1, high1] = std::minmax_element(voice.levels.begin() + 400, voice.levels.end());
			ok &= check(*low1 > 0.0f && *high1 > 2.0f * *low1, "a voice without attacks still leads by its swells");
			ok &= check(over.allocations == 0, "listening allocates nothing");
			return ok;
		}

		bool colourAndRoom()
		{
			bool ok = true;
			// The same peak all along, the filter closes from 2 to 3 s and opens again from 4 to 5 s.
			const auto cutoff = [](double t) { return 8000.0 * std::pow(200.0 / 8000.0, std::clamp(t < 3.5 ? t - 2.0 : 5.0 - t, 0.0, 1.0)); };
			Sound sweep = made([&](double t) { return saw(t, cutoff(t)); });
			const int chunk = static_cast<int>(DEFAULT_SAMPLE_RATE / 110.0);
			for (std::size_t i = 0; i < sweep.size(); i += chunk)
			{
				const auto end = std::min(sweep.size(), i + chunk);
				float top = 1.0e-6f;
				for (auto k = i; k < end; ++k)
					top = std::max(top, std::abs(sweep[k]));
				for (auto k = i; k < end; ++k)
					sweep[k] *= 0.5f / top;
			}
			const auto at = [](const std::vector<float> &row, double t) { return row[static_cast<std::size_t>(t * DEFAULT_SAMPLE_RATE / 128.0)]; };
			const auto heard = listen(sweep);
			FeelInput plain;
			plain.tone = 0.0f;
			const auto level = listen(sweep, DEFAULT_SAMPLE_RATE, 128, 1.0f, plain);
			std::printf("    Filter at one peak: closed %.2f, open again %.2f (tone at 0: %.2f, %.2f)\n",
				at(heard.levels, 3.5), at(heard.levels, 5.8), at(level.levels, 3.5), at(level.levels, 5.8));
			ok &= check(at(heard.colours, 3.5) < -0.9f && at(heard.colours, 5.8) > 0.5f && at(heard.levels, 5.8) > 1.8f * at(heard.levels, 3.5),
				"closing a filter calms the effort, opening it brings it back, at the same peak");
			ok &= check(std::abs(at(level.levels, 5.8) - at(level.levels, 3.5)) < 0.03f, "with the tone at 0, only the level counts");
			const auto bass = listen(made([](double t) { return 0.5 * std::sin(TURN * 55.0 * t); })), whistle = listen(made([](double t) { return 0.5 * std::sin(TURN * 1760.0 * t); }));
			ok &= check(std::abs(at(bass.levels, 5.0) - at(whistle.levels, 5.0)) < 0.03f, "a steady bass is not taken for soft playing");

			const FeelInput ear;
			bool climbs = true;
			for (int db = -47; db <= 0; ++db)
				climbs &= ear.effort(FeelInput::amplitude(static_cast<float>(db))) > ear.effort(FeelInput::amplitude(static_cast<float>(db - 1)));
			ok &= check(climbs && ear.effort(1.0f) < 0.9f && ear.effort(1.0f, 1.0f) < 1.0f && ear.effort(0.001f, 1.0f) == 0.0f,
				"there is always room above a strong stroke, and silence stays silent");
			return ok;
		}

		bool sameEar()
		{
			bool ok = true;
			std::vector<Pluck> notes;
			for (double t : every(0.2, 0.5))
				notes.push_back({t, 220.0, 0.1 + 0.05 * t, 1.0});
			const auto sound = strings(notes);
			const auto once = listen(sound), wide = listen(sound, DEFAULT_SAMPLE_RATE, 128, -1.0f);
			const auto same = [](const Hearing &a, const Hearing &b, double time, float strength)
			{
				return a.strokes.size() == b.strokes.size() && std::equal(a.strokes.begin(), a.strokes.end(), b.strokes.begin(), [&](const Stroke &x, const Stroke &y)
					{ return std::abs(x.at - y.at) <= time && std::abs(x.strength - y.strength) <= strength; });
			};
			ok &= check(!once.strokes.empty() && same(once, listen(sound, DEFAULT_SAMPLE_RATE, 1), 1e-9, 0.0f) && same(once, listen(sound, DEFAULT_SAMPLE_RATE, 2048), 1e-9, 0.0f),
				"the same strokes whatever the block, live or in an offline render");
			ok &= check(same(once, wide, 1e-9, 0.0f), "opposite channels do not cancel each other out");
			for (double rate : {48000.0, 96000.0})
				ok &= check(same(once, listen(strings(notes, rate), rate), 0.011, 0.05f), "the same ear at another sample rate");
			const auto first = once.strokes.front().strength, last = once.strokes.back().strength;
			std::printf("    Ten strokes that grow: %.2f to %.2f\n", first, last);
			ok &= check(last > 1.8f * first, "a stroke is heard with the strength of its whole attack");

			// Stop, silence and bypass leave nothing behind.
			auto field = std::make_unique<AttackField>();
			TransportState transport;
			const auto pass = [&](bool playing, double seconds, double level)
			{
				transport.playing = playing;
				field->begin(transport, DEFAULT_SAMPLE_RATE);
				const int count = static_cast<int>(seconds * DEFAULT_SAMPLE_RATE);
				for (int i = 0; i < count; ++i)
				{
					const double v = level * std::sin(TURN * 220.0 * i / DEFAULT_SAMPLE_RATE);
					field->collect(0, {v, v});
					field->hear(i);
				}
				field->advance(count);
			};
			pass(false, 1.0, 0.5);
			ok &= check(field->gesture().start < 0.0 && field->energy() == 0.0f, "nothing is asked of the band while stopped");
			pass(true, 0.5, 0.5);
			ok &= check(field->gesture().start < 0.0 && field->energy() > 0.0f, "a sound already ringing at Play is not a new stroke");
			field->listen(0);
			pass(true, 0.1, 0.5);
			ok &= check(field->energy() == 0.0f && field->colour(0) == 0.0f && field->meter(0) > 0.0f, "bypassed, the ear forgets and the meter still reads");
			return ok;
		}
	}

	namespace
	{
		// The same phrase, by an input and by the keys of a track: strings that grow, whatever the numbers the keys send.
		bool sameEarForTheHands()
		{
			bool ok = true;
			std::vector<Pluck> notes;
			for (int i = 0; i < 26; ++i)
				notes.push_back({0.3 + 0.2 * i, 110.0 * std::pow(2.0, (i % 5) / 12.0), i < 17 ? 0.12 : 0.30, 0.4});
			// The force of the keys before it grows: of a light hand, a common one, a heavy one, and of a common one on a softer instrument.
			double usual[5]{}, grown[5]{};
			int which = 0;
			for (const auto &[keys, velocity, loud] : {std::tuple{false, 0.0f, 1.0f}, {true, 0.25f, 1.0f}, {true, 0.5f, 1.0f}, {true, 0.75f, 1.0f}, {true, 0.5f, 0.4f}})
			{
				auto field = std::make_unique<AttackField>();
				field->hearSound(1, keys);
				const auto sound = strings(notes);
				TransportState transport;
				transport.playing = true;
				std::size_t next = 0;
				int heard = 0;
				double before = 0.0;
				AllocationTracker::begin();
				for (int from = 0; from + 64 <= static_cast<int>(sound.size()); from += 64)
				{
					const double at = from / DEFAULT_SAMPLE_RATE;
					if (at > notes.back().at + 0.2)
						break;
					transport.ppq = 2.0 * at;
					field->begin(transport, DEFAULT_SAMPLE_RATE);
					if (next < notes.size() && at >= notes[next].at)
					{
						if (next == 17)
							usual[which] = field->source(keys ? 1 : SEQ_TRACKS).push();
						if (keys)
							field->touch(60, static_cast<float>(FeelSource::effort(FeelSource::odds(velocity) + (next < 17 ? 0.0 : 1.6))), 2u, true);
						++next;
					}
					for (int i = 0; i < 64; ++i)
					{
						const double now = loud * sound[static_cast<std::size_t>(from + i)];
						if (keys)
							field->collectHands(1, now, now);
						else
							field->collect(0, {now, now});
						field->hear(i);
					}
					field->advance(64);
					const double accent = field->source(keys ? 1 : SEQ_TRACKS).accent();
					heard += std::exchange(before, accent) != accent ? 1 : 0;
				}
				const int allocations = AllocationTracker::end();
				grown[which] = field->source(keys ? 1 : SEQ_TRACKS).push();
				std::printf("    %s %.2f, sound x%.1f: %+.2f, then %+.2f when the phrase grows\n", keys ? "keys at" : "an input", velocity, loud, usual[which], grown[which]);
				++which;
				ok &= check(allocations == 0 && heard > 20, "every stroke is there, nothing is allocated");
			}
			for (int i = 0; i < which; ++i)
				ok &= check(grown[i] > 0.5 && grown[i] > usual[i] + 0.5, "a phrase that grows carries the others, by an input as by keys, under a light hand as under a heavy one");
			ok &= check(usual[1] > -0.5 && usual[1] <= usual[2] && usual[2] <= usual[3], "a light hand is no timid one, a heavy one still counts");
			ok &= check(std::abs(grown[4] - grown[2]) < 0.35 && std::abs(usual[4] - usual[2]) < 0.35, "a softer instrument says the same");

			// A key without a sound leads nobody.
			auto field = std::make_unique<AttackField>();
			field->hearSound(1, true);
			TransportState transport;
			transport.playing = true;
			for (int block = 0; block < 400; ++block)
			{
				transport.ppq = block * 512.0 / DEFAULT_SAMPLE_RATE * 2.0;
				field->begin(transport, DEFAULT_SAMPLE_RATE);
				if (block % 40 == 0)
					field->touch(60, 1.0f, 2u, true);
				for (int i = 0; i < 512; ++i)
					field->hear(i);
				field->advance(512);
			}
			return ok & check(field->source(1).presence() == 0.0, "keys that make no sound lead nobody");
		}
	}

	bool FeelEarTest::run()
	{
		const bool strokes = strokesOfEveryPlayer(), colour = colourAndRoom(), same = sameEar(), hands = sameEarForTheHands();
		return strokes && colour && same && hands;
	}
}
