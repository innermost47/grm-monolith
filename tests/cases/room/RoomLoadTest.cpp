// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/room/RoomLoadTest.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <memory>
#include <random>
#include <vector>
#include "core/room/absorption/AbsorptionBank.h"
#include "core/room/RoomDSP.h"
#include "support/reference/SolvedRoom.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		constexpr double SIZE = 8.0, ABSORPTION = 0.2;
		constexpr int BLOCKS = 200;
		constexpr double MAX_DIFFERENCE = 1e-12; // rounding alone
		constexpr double MAX_ROOM_LOAD = 0.10;	  // of the time a block lasts, one module playing

		// One path's loss, written as its equations.
		struct SinglePath
		{
			LineLoss loss;
			double low = 0.0, x1[ROOM_EQ_SECTIONS] = {}, x2[ROOM_EQ_SECTIONS] = {}, y1[ROOM_EQ_SECTIONS] = {}, y2[ROOM_EQ_SECTIONS] = {};

			double process(double x, const LineLoss &target, int elapsed)
			{
				// The scalar reference must follow the same wall transition as the bank.
				if (elapsed < ROOM_LOSS_TURN)
				{
					const double share = 1.0 / (ROOM_LOSS_TURN - elapsed);
					const auto glide = [share](double &value, double to) { value = share == 1.0 ? to : value + (to - value) * share; };
					glide(loss.pole, target.pole);
					for (int s = 0; s < ROOM_EQ_SECTIONS; ++s)
					{
						auto &c = loss.eq[s];
						const auto &t = target.eq[s];
						glide(c.b0, t.b0);
						glide(c.b1, t.b1);
						glide(c.b2, t.b2);
						glide(c.a1, t.a1);
						glide(c.a2, t.a2);
					}
				}
				x = low = (1.0 - loss.pole) * x + loss.pole * low;
				for (int s = 0; s < ROOM_EQ_SECTIONS; ++s)
				{
					const auto &c = loss.eq[s];
					const double y = c.b0 * x + c.b1 * x1[s] + c.b2 * x2[s] - c.a1 * y1[s] - c.a2 * y2[s];
					x2[s] = x1[s];
					x1[s] = x;
					y2[s] = y1[s];
					y1[s] = y;
					x = y;
				}
				return x;
			}
		};

		double bankDifference(const RoomConfig &first, const RoomConfig &second)
		{
			AbsorptionBank<ROOM_LINES> bank;
			SinglePath paths[ROOM_LINES];
			std::mt19937 random(1);
			std::uniform_real_distribution<double> noise(-1.0, 1.0);
			double worst = 0.0;
			const int samples = static_cast<int>(DEFAULT_SAMPLE_RATE / 2);
			for (int n = 0; n < samples; ++n)
			{
				const auto &config = n < samples / 2 ? first : second; // the losses change while it runs
				if (n % (samples / 2) == 0)
					for (int i = 0; i < ROOM_LINES; ++i)
						bank.configure(i, config.loss[i]);
				double x[ROOM_LINES], expected[ROOM_LINES];
				for (int i = 0; i < ROOM_LINES; ++i)
				{
					x[i] = noise(random);
					expected[i] = paths[i].process(x[i], config.loss[i], n % (samples / 2));
				}
				bank.process(x);
				for (int i = 0; i < ROOM_LINES; ++i)
					worst = std::max(worst, std::abs(x[i] - expected[i]));
			}
			return worst;
		}

		bool meterTaps(const RoomConfig &config)
		{
			auto heard = std::make_unique<RoomDSP>(), measured = std::make_unique<RoomDSP>();
			for (auto *room : {heard.get(), measured.get()})
			{
				room->prepare(DEFAULT_SAMPLE_RATE);
				room->applyConfig(config);
			}
			SpotSignals in, direct;
			bool arrived = false, tail = false;
			for (int i = 0; i < 16000; ++i)
			{
				if (i == 8000 || i == 12000)
				{
					auto next = config;
					next.heard = i == 12000;
					heard->applyConfig(next);
					measured->applyConfig(next);
				}
				in.source[0] = in.left[0] = i % 8000 == 0 ? 1.0 : 0.0;
				double l, r, a, b;
				heard->process(in, l, r);
				measured->process(in, a, b, &direct);
				if (l != a || r != b || direct.right[0] != 0.0 || direct.left[1] != 0.0)
					return false;
				arrived |= std::abs(direct.left[0]) > 1e-5;
				tail |= i > 1000 && std::abs(r) > 1e-8;
			}
			return arrived && tail;
		}

		double load(const RoomConfig &config, int modules)
		{
			using Clock = std::chrono::steady_clock;
			auto room = std::make_unique<RoomDSP>();
			room->prepare(DEFAULT_SAMPLE_RATE);
			room->applyConfig(config);
			std::vector<double> times;
			double heard = 0.0;
			for (int b = 0, n = 0; b < BLOCKS; ++b)
			{
				const auto start = Clock::now();
				for (int i = 0; i < RENDER_BLOCK_SIZE; ++i, ++n)
				{
					SpotSignals in;
					const double x = std::sin(0.03 * n);
					for (int m = 0; m < modules; ++m)
						in.source[m] = in.left[m] = in.right[m] = x;
					double l, r;
					room->process(in, l, r);
					heard += l + r;
				}
				times.push_back(std::chrono::duration<double>(Clock::now() - start).count());
			}
			std::nth_element(times.begin(), times.begin() + BLOCKS / 2, times.end());
			return std::isfinite(heard) ? times[BLOCKS / 2] / (RENDER_BLOCK_SIZE / DEFAULT_SAMPLE_RATE) : 1.0;
		}
	}

	bool RoomLoadTest::run()
	{
		const auto live = SolvedRoom::make(SIZE, ABSORPTION), dull = SolvedRoom::make(SIZE / 2.0, 2.0 * ABSORPTION);
		const double difference = bankDifference(live, dull);
		const bool same = difference < MAX_DIFFERENCE;
		std::printf("  [%s] side by side, the losses are those of each path alone (difference %.1e)\n", same ? "ok" : "FAIL", difference);
		const double one = load(live, 1), all = load(live, NUM_MODULES);
		const bool light = one < MAX_ROOM_LOAD;
		std::printf("  [%s] the room takes %.1f %% of the time with one module (need < %.0f), %.1f %% with all\n", light ? "ok" : "FAIL",
					100.0 * one, 100.0 * MAX_ROOM_LOAD, 100.0 * all);
		const bool taps = meterTaps(live);
		std::printf("  [%s] direct meter taps stay separate and the room output is sample-identical through bypass\n", taps ? "ok" : "FAIL");
		return same && light && taps;
	}
}
