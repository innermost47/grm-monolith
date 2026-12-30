// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/feel/FeelExchangeTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
#include "core/feel/answer/ExchangeConstants.hpp"
#include "core/feel/answer/FeelExchange.h"
#include "support/stage/FeelSong.h"

namespace grmtest
{
	namespace
	{
		using Beats = std::vector<std::pair<double, float>>; // quarters, force
		using Floor = FeelMirror::Floor;

		bool check(bool ok, const char *what)
		{
			std::printf("    [%s] %s\n", ok ? "ok" : "FAIL", what);
			return ok;
		}

		// A hand that is never twice the same, and yet the same at each run: some milliseconds.
		double wobble(int i) { return 0.008 * std::sin(12.9898 * i); }

		// What the exchange takes up of these strokes, `after` quarters after the last one.
		FeelExchange asked(const Beats &strokes, const SequencerGrid &grid, double secondsPerQuarter, double after, bool &found, double &now, bool swung = false)
		{
			FeelFigure trail;
			int i = 0;
			for (const auto &[at, force] : strokes)
				trail.add(std::max(0.0, at + (swung && at != std::floor(at) ? 0.14 : 0.0) + wobble(i++) / secondsPerQuarter), force);
			now = strokes.back().first + after;
			FeelExchange one;
			found = one.listen(trail, grid, 0.0, now, secondsPerQuarter);
			return one;
		}

		// The rhythm of the answer is the one of the last strokes, brought further by whole bars or halves of them.
		bool repeats(const Exchange &answer, const Beats &strokes, double bar, double now, double secondsPerQuarter)
		{
			if (answer.count < exchange::LEAST || answer.count > static_cast<int>(strokes.size()))
				return false;
			const auto from = strokes.size() - static_cast<std::size_t>(answer.count);
			const double moved = answer.first().quarter - strokes[from].first, half = 2.0 * moved / bar;
			bool same = std::abs(half - std::round(half)) < 1.0e-6 && answer.first().quarter >= now + 0.99 * exchange::READY / secondsPerQuarter && answer.first().quarter < now + bar + exchange::READY / secondsPerQuarter;
			for (int i = 0; i < answer.count; ++i)
			{
				const auto &one = strokes[from + static_cast<std::size_t>(i)];
				const auto &its = answer.strokes[static_cast<std::size_t>(i)];
				same &= std::abs(its.quarter - moved - one.first) < 1.0e-6 && std::abs(its.force - one.second) < 1.0e-6f;
			}
			const double length = strokes.back().first - strokes[from].first, bars = answer.until / bar;
			return same && length <= 1.5 * bar + 1.0e-6 && std::abs(answer.end - strokes.back().first - moved) < 1.0e-6 && answer.until >= answer.end + length - 1.0e-6 && std::abs(bars - std::round(bars)) < 1.0e-6;
		}

		bool takesThePhraseUp()
		{
			bool ok = true;
			struct Phrase
			{
				const char *what;
				Beats strokes;
				SequencerGrid grid;
				int taken; // how many of its strokes
			};
			Beats running;
			for (int i = 0; i < 55; ++i)
				running.push_back({0.25 * i, i % 4 == 0 ? 0.9f : 0.5f});
			const std::vector<Phrase> phrases{
				{"a bar and a half", {{0.0, 0.9f}, {0.75, 0.6f}, {1.5, 0.9f}, {2.5, 0.7f}, {3.25, 0.8f}, {4.0, 0.9f}, {4.75, 0.6f}, {5.5, 0.9f}}, {}, 8},
				{"after a breath", {{0.0, 0.9f}, {0.5, 0.6f}, {1.0, 0.9f}, {3.0, 0.9f}, {3.5, 0.6f}, {4.25, 0.8f}, {5.0, 0.7f}, {5.75, 0.9f}}, {}, 5},
				{"triplets", {{0.0, 0.9f}, {1.0 / 3.0, 0.5f}, {2.0 / 3.0, 0.6f}, {1.0, 0.8f}, {4.0 / 3.0, 0.5f}, {5.0 / 3.0, 0.6f}, {2.0, 0.9f}, {7.0 / 3.0, 0.5f}, {8.0 / 3.0, 0.6f}}, {}, 9},
				{"a shuffle", {{0.0, 0.9f}, {0.5, 0.6f}, {1.0, 0.8f}, {1.5, 0.6f}, {2.0, 0.9f}, {2.5, 0.6f}, {3.0, 0.7f}, {3.5, 0.6f}, {4.0, 0.9f}, {4.5, 0.6f}, {5.0, 0.8f}, {5.5, 0.6f}}, {}, 12},
				{"7/8", {{0.0, 0.9f}, {1.0, 0.6f}, {2.0, 0.8f}, {2.5, 0.5f}, {3.0, 0.7f}, {3.5, 0.9f}, {4.5, 0.6f}, {5.0, 0.8f}}, {708, false, 1}, 8},
				{"3/4", {{0.0, 0.9f}, {0.5, 0.5f}, {1.0, 0.7f}, {1.5, 0.6f}, {2.0, 0.8f}, {2.5, 0.5f}}, {304, false, 1}, 6},
				{"no end in sight", running, {}, 23}};
			for (const auto &one : phrases)
				for (const double bpm : {50.0, 90.0, 120.0, 180.0})
				{
					bool found = false;
					double now = 0.0;
					const auto exchange = asked(one.strokes, one.grid, 60.0 / bpm, 0.35 * bpm / 60.0, found, now, std::string(one.what) == "a shuffle");
					const auto &answer = exchange.current();
					const bool right = found && answer.count == one.taken && repeats(answer, one.strokes, one.grid.barQuarters(), now, 60.0 / bpm);
					if (!right || bpm == 120.0)
						std::printf("      %s, %.0f BPM: stops at %.2f, heard at %.2f; %d strokes from %.2f to %.2f, waits until %.2f\n", one.what, bpm, one.strokes.back().first, now, answer.count, answer.first().quarter, answer.end, answer.until);
					ok &= check(right, one.what);
				}
			bool found = true;
			double now = 0.0;
			asked({{0.0, 0.9f}, {1.0, 0.8f}}, {}, 0.5, 0.5, found, now);
			ok &= check(!found, "two notes are no phrase");
			return ok;
		}

		bool weighsIt()
		{
			bool ok = true, found = false;
			double now = 0.0;
			const Beats hanging{{0.0, 0.9f}, {0.75, 0.6f}, {1.5, 0.9f}, {2.5, 0.7f}, {3.25, 0.8f}}, landed{{0.0, 0.9f}, {0.75, 0.6f}, {1.5, 0.9f}, {2.5, 0.7f}, {4.0, 0.9f}};
			const FeelExchange::Call usual{0, 1.2, exchange::SHARE, {0.6, 0.0, 0.0}};
			const auto answers = [&](FeelExchange &one, FeelExchange::Call call, const Beats &strokes, int other = Exchange::NOBODY)
			{
				FeelFigure trail;
				for (const auto &[at, force] : strokes)
					trail.add(at, force);
				one.listen(trail, {}, 0.0, strokes.back().first + 0.6, 0.5);
				one.weigh(call);
				if (other != Exchange::NOBODY)
				{
					call.track = other;
					one.weigh(call);
				}
				return one.answers(3) ? one.current().track : Exchange::NOBODY;
			};
			const auto fresh = [&](FeelExchange::Call call, const Beats &strokes)
			{
				FeelExchange one;
				return answers(one, call, strokes) != Exchange::NOBODY;
			};
			auto never = usual, always = usual, floats = usual, calm = usual, cold = usual;
			never.open = 0.0;
			never.energy = always.energy = 2.0;
			always.open = 1.0;
			always.energy = calm.energy = 0.45;
			floats.pulse = {0.0, 0.9, 0.0};
			cold.open = 0.25;
			ok &= check(fresh(usual, hanging) && !fresh(usual, landed), "a phrase that hangs is answered, one that has landed on the first beat is over");
			ok &= check(!fresh(never, hanging) && !fresh(cold, hanging) && fresh(always, landed), "the knob: never, seldom, each time");
			ok &= check(!fresh(floats, hanging), "a pulse that floats: there is no rhythm to take up");
			{
				FeelExchange one;
				std::string story;
				for (int i = 0; i < 6; ++i) // nobody ever comes back
				{
					const bool his = answers(one, usual, hanging) != Exchange::NOBODY;
					story += his ? 'a' : '.';
					if (his)
						one.ignored();
				}
				std::printf("      nobody comes back: %s\n", story.c_str());
				ok &= check(story[0] == 'a' && story[1] == '.' && story.find('a', 2) != std::string::npos, "left alone, he keeps silent the next time, and tries again later");
				story.clear();
				for (int i = 0; i < 6; ++i)
				{
					const bool his = answers(one, usual, hanging) != Exchange::NOBODY;
					story += his ? 'a' : '.';
					if (his)
						one.returned();
				}
				std::printf("      his answers are taken: %s\n", story.c_str());
				ok &= check(story.substr(2) == "aaaa", "his answers are taken: the exchange goes on");
			}
			{
				FeelExchange one;
				std::vector<int> who;
				for (int i = 0; i < 4; ++i)
				{
					who.push_back(answers(one, usual, hanging, 2));
					one.returned();
				}
				ok &= check(who == std::vector<int>{0, 2, 0, 2}, "two drummers: one at a time, each in his turn");
			}
			return ok;
		}

		// He plays into a microphone, and the loudspeakers send the answer back into it.
		bool isNotItsOwnGuest()
		{
			constexpr double DT = 0.01, QUARTER = 0.5;
			constexpr int VOICE = SEQ_TRACKS;
			const auto mirror_ = std::make_unique<FeelMirror>();
			Ensemble them;
			for (int t = 0; t <= SEQ_TRACKS; ++t)
				them.hands[static_cast<std::size_t>(t)] = 1u << t;
			them.listening = them.drums = 1u;
			them.shares[0] = 1.0;
			them.answers[0] = 1.0;
			them.energy[0] = 1.2;
			TransportState transport;
			transport.playing = true;
			mirror_->begin(transport, -1.0);
			const Beats bar{{0.0, 0.9f}, {0.5, 0.6f}, {1.0, 0.8f}, {1.5, 0.6f}, {2.5, 0.9f}, {3.25, 0.8f}};
			double last = -1.0;
			int echoes = 0, played = 0, held = 0;
			bool shared = false, returned = false;
			for (int i = 1; i < 1600; ++i)
			{
				const double at = i * DT, quarter = at / QUARTER;
				const auto falls = [&](double beat) { return beat > quarter - DT / QUARTER && beat <= quarter; };
				if (quarter < 11.0)
					for (const auto &[beat, force] : bar)
						if (falls(beat + 4.0 * std::floor(quarter / 4.0)))
						{
							mirror_->strike(VOICE, at, quarter, force);
							last = at;
						}
				if (const auto *answer = mirror_->answer(quarter))
				{
					for (int s = 0; s < answer->count; ++s)
					{
						const double its = answer->strokes[static_cast<std::size_t>(s)].quarter;
						if (falls(its))
						{
							mirror_->sounded(at);
							++played;
						}
						if (falls(its + 0.02 / QUARTER)) // what the microphone hears of it
						{
							mirror_->strike(VOICE, at, quarter, 0.5f);
							++echoes;
						}
					}
					held += mirror_->floor(0) == Floor::Answers ? 1 : 0;
				}
				else if (played > 0 && mirror_->floor(0) == Floor::Leaves && !returned)
				{
					mirror_->strike(VOICE, at, quarter, 0.8f); // himself, this time
					returned = true;
				}
				else if (returned)
					shared |= mirror_->floor(0) == Floor::Shared;
				mirror_->sound(0, at, last >= 0.0 && at - last < 0.1 ? 0.5 : 0.001, DT);
				mirror_->step(DT, at, quarter, QUARTER, 0u, them);
			}
			std::printf("      %d strokes of the answer, %d of them heard again by the microphone\n", played, echoes);
			return check(played >= 4 && echoes == played && held > 10, "its own strokes in the microphone are not his return") && check(returned && shared, "his own stroke is");
		}

		// Tablas with a sparse rhythm, a hand on the keys of another module, time that goes by.
		struct Scene
		{
			FeelSong song;
			double at = 0.0;
			int block;
			std::vector<LiveTurn::Note> seen;	 // of the answer
			std::vector<double> when;			 // when each came
			std::vector<float> sound;
			double from = -1.0, to = -1.0, waits = -1.0; // the answer, as the interface sees it; the end of the wait
			std::size_t allocations = 0;

			explicit Scene(float open = exchange::SHARE, int modules = 1, int size = 256) : song("Tabla", 0.8f, modules, 0.0f, mirror::SHARE, 0, open), block(size)
			{
				for (int m = 0; m < modules; ++m)
					song.write(m, beats(38 - 2 * m, m));
			}
			// A figure every bar; the last one is cut before this place of its bar.
			void play(int bars, double cut)
			{
				const double start = std::ceil(at / 4.0 - 1.0e-9) * 4.0;
				for (int bar = 0; bar < bars; ++bar)
					for (const auto &[beat, force] : Beats{{0.0, 0.95f}, {0.5, 0.6f}, {1.0, 0.8f}, {1.5, 0.6f}, {1.75, 0.7f}, {2.5, 0.9f}, {3.0, 0.7f}, {3.25, 0.8f}})
						if (bar + 1 < bars || beat < cut)
							song.hand.push_back({start + 4.0 * bar + beat, 0.12, force, 60 + static_cast<int>(4.0 * beat)});
			}
			void until(double end)
			{
				constexpr double STEP = 0.125;
				for (; at < end - 1.0e-9; at += STEP)
				{
					const auto some = song.play(STEP, block, true, at);
					allocations += song.stage.allocations;
					sound.insert(sound.end(), some.begin(), some.end());
					const auto floor = song.feel->floor(0);
					const double now = at + STEP;
					if (floor == Floor::Answers)
					{
						from = from < 0.0 ? now : from;
						to = now;
					}
					if (floor == Floor::Leaves)
						waits = now;
					const auto &turn = song.live->latest(0);
					if (static_cast<std::size_t>(turn.answered) > seen.size())
						for (auto i = seen.size(); i < static_cast<std::size_t>(turn.answered); ++i)
						{
							seen.push_back(turn.answers[i]);
							when.push_back(now);
						}
				}
			}
			void forget()
			{
				seen.clear();
				when.clear();
				from = to = waits = -1.0;
			}
			double loud(double a, double b) const // of the sound, against its loudest
			{
				const auto place = [this](double quarter) { return std::min(sound.size(), static_cast<std::size_t>(quarter * PhraseStage::QUARTER_SAMPLES)); };
				float most = 0.0f, all = 1.0e-9f;
				for (std::size_t i = 0; i < sound.size(); ++i)
				{
					all = std::max(all, std::abs(sound[i]));
					if (i >= place(a) && i < place(b))
						most = std::max(most, std::abs(sound[i]));
				}
				return most / all;
			}
		};

		bool inASong()
		{
			bool ok = true;
			{
				// Four bars, cut after the third beat of the last one; then he comes back, and stops again.
				Scene s;
				s.play(4, 2.9);
				s.until(26.0);
				std::printf("      he stops at 14.50: the tabla answers from %.2f to %.2f with %d strokes, and waits until %.2f\n", s.from, s.to, static_cast<int>(s.seen.size()), s.waits);
				ok &= check(s.seen.size() >= 5 && s.when.front() > 15.0 && s.when.back() < 22.0, "it answers with the strokes of his phrase, once");
				ok &= check(s.loud(15.5, s.when.front() - 0.13) < 0.5 * s.loud(s.when.front() - 0.13, s.when.back()), "a silence before");
				ok &= check(s.waits > s.to + 1.0 && s.waits <= 28.0, "then it leaves him the floor");
				ok &= check(s.song.live->latest(0).answered == 0, "and its strokes go out of sight");
				ok &= check(s.allocations == 0, "without asking for memory");
				s.until(28.0);
			}
			{
				Scene s;
				s.play(4, 2.9);
				s.until(20.0);
				const auto first = s.seen.size();
				const double back = std::ceil(s.at / 4.0) * 4.0;
				s.play(3, 2.9); // he takes the floor again, and stops again
				s.until(back + 0.5);
				ok &= check(s.song.feel->floor(0) == Floor::Shared && !s.song.feel->quiet(0, s.at), "he is back: so is it, at once");
				s.forget();
				s.until(back + 18.0);
				ok &= check(first >= 5 && s.seen.size() >= 5, "he stops again: the exchange goes on");
			}
			{
				// He comes back in the middle of the answer.
				Scene s;
				s.play(4, 2.9);
				while (s.seen.size() < 2 && s.at < 24.0)
					s.until(s.at + 0.125);
				const double back = s.at;
				for (double at = back; at < back + 8.0; at += 0.5)
					s.song.hand.push_back({at, 0.1, 0.8f, 64});
				const auto before = s.seen.size();
				s.until(back + 4.0);
				std::printf("      back at %.2f, after %d strokes of the answer: %d in all\n", back, static_cast<int>(before), static_cast<int>(s.seen.size()));
				ok &= check(before >= 2 && s.seen.size() <= before + 1 && s.song.feel->floor(0) == Floor::Shared, "he comes back during the answer: it gives him the floor");
				ok &= check(s.loud(back + 1.0, back + 4.0) > 0.02, "and goes along with him");
			}
			for (const auto &[open, what] : {std::pair{0.0f, "the knob at zero: only the silence"}, {1.0f, "right up: it answers"}})
			{
				Scene s(open);
				s.play(4, 2.9);
				s.until(24.0);
				ok &= check(s.seen.empty() == (open == 0.0f) && s.loud(18.0, 24.0) > 0.02, what);
			}
			{
				// A phrase that ends on the first beat, and a silence alone.
				Scene landed, silence;
				landed.play(5, 0.1);
				landed.until(28.0);
				silence.until(16.0);
				ok &= check(landed.seen.empty() && silence.seen.empty(), "a phrase that has landed, a silence alone: no answer");
			}
			{
				// Whatever the host asks for at once, the same answer.
				Scene small(exchange::SHARE, 1, 64), large(exchange::SHARE, 1, 1024);
				double most = 0.0, apart = 0.0;
				for (auto *one : {&small, &large})
				{
					one->play(4, 2.9);
					one->until(24.0);
				}
				for (std::size_t i = 0; i < small.sound.size(); ++i)
				{
					most = std::max(most, std::abs(static_cast<double>(small.sound[i])));
					apart = std::max(apart, std::abs(static_cast<double>(small.sound[i]) - large.sound[i]));
				}
				std::printf("      blocks of 64 and 1024: %.2e apart, at %.3f\n", apart, most);
				ok &= check(!small.seen.empty() && small.seen == large.seen && apart < 1.0e-3 * most, "blocks of 64 or 1024, the same");
			}
			{
				// The host goes back four bars in the middle of the answer; somewhere else, off the bars.
				for (const double jump : {-16.0, 5.3})
				{
					Scene s;
					s.play(4, 2.9);
					while (s.seen.size() < 2 && s.at < 24.0)
						s.until(s.at + 0.125);
					s.song.hand.clear();
					const auto before = s.seen.size();
					s.at += jump;
					s.until(s.at + 12.0);
					ok &= check(before >= 2 && s.song.feel->floor(0) == Floor::Shared && !s.song.feel->quiet(0, s.at), "the host jumps during the answer: nothing stays silent");
				}
			}
			return ok;
		}
	}

	bool FeelExchangeTest::run()
	{
		bool ok = takesThePhraseUp();
		ok &= weighsIt();
		ok &= isNotItsOwnGuest();
		ok &= inASong();
		return ok;
	}
}
