// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/SolverThreadTest.h"
#include <chrono>
#include <cstdio>
#include <functional>
#include <limits>
#include <thread>
#include "core/NetworkSolver.h"
#include "core/ParameterRegistry.h"
#include "core/SolverThread.h"
#include "core/TripleBuffer.hpp"
#include "support/FakeParameterSource.h"

namespace grmtest
{
	namespace
	{
		constexpr auto WAIT_TIMEOUT = std::chrono::seconds(3);
		constexpr auto QUIET_PERIOD = std::chrono::milliseconds(200);

		// Polls the exchange until a model satisfying `accept` arrives or the timeout expires.
		bool waitForModel(instrument::TripleBuffer<instrument::Model> &exchange, instrument::Model &received,
						  const std::function<bool(const instrument::Model &)> &accept, std::chrono::milliseconds timeout)
		{
			const auto deadline = std::chrono::steady_clock::now() + timeout;
			while (std::chrono::steady_clock::now() < deadline)
			{
				if (const auto *m = exchange.consume())
				{
					received = *m;
					if (accept(received))
						return true;
				}
				std::this_thread::sleep_for(std::chrono::milliseconds(1));
			}
			return false;
		}

		bool sameRoom(const instrument::Model &a, const instrument::Model &b)
		{
			const auto &x = a.room;
			const auto &y = b.room;
			for (int i = 0; i < instrument::ROOM_LINES; ++i)
			{
				if (x.line_lens[i] != y.line_lens[i] || x.loss[i].gain != y.loss[i].gain || x.decay_lens[i] != y.decay_lens[i])
					return false;
			}
			for (int m = 0; m < instrument::NUM_MODULES; ++m)
			{
				if (x.direct_len[m] != y.direct_len[m] || x.direct_gain[m] != y.direct_gain[m] || x.direct_loss[m].gain != y.direct_loss[m].gain)
					return false;
			}
			return x.wet == y.wet;
		}

		bool expect(bool condition, const char *message)
		{
			std::printf("[%s] %s\n", condition ? "PASS" : "FAIL", message);
			return condition;
		}
	}

	bool SolverThreadTest::run()
	{
		FakeParameterSource source;
		instrument::TripleBuffer<instrument::Model> exchange;
		instrument::SolverThread solver(source, exchange);
		instrument::Model received;
		bool ok = true;

		auto expectedFor = [&](double rate)
		{
			instrument::Model expected;
			instrument::NetworkSolver::solve(instrument::ParameterRegistry::snapshot(source), rate, expected);
			return expected;
		};

		ok &= expect(!waitForModel(exchange, received, [](const auto &) { return true; }, QUIET_PERIOD),
					 "no model is published before a sample rate is known");

		solver.setSampleRate(48000.0);
		ok &= expect(waitForModel(exchange, received, [](const auto &m) { return m.solvedSampleRate == 48000.0; }, WAIT_TIMEOUT) &&
						 sameRoom(received, expectedFor(48000.0)),
					 "initial model is solved at 48 kHz");

		solver.setSampleRate(96000.0);
		ok &= expect(waitForModel(exchange, received, [](const auto &m) { return m.solvedSampleRate == 96000.0; }, WAIT_TIMEOUT) &&
						 sameRoom(received, expectedFor(96000.0)),
					 "sample-rate change triggers a re-solve at 96 kHz without any parameter change");

		source.set("coup_room", 30.0f);
		ok &= expect(waitForModel(exchange, received, [&](const auto &m) { return sameRoom(m, expectedFor(96000.0)); }, WAIT_TIMEOUT),
					 "parameter change triggers a re-solve");

		source.set("m1_thickness", std::numeric_limits<float>::quiet_NaN());
		ok &= expect(!waitForModel(exchange, received, [](const auto &) { return true; }, QUIET_PERIOD),
					 "an unsolvable parameter set publishes nothing (audio keeps the last valid model)");

		source.set("m1_thickness", 0.002f);
		ok &= expect(waitForModel(exchange, received, [](const auto &m) { return m.modules[0].thickness == 0.002f; }, WAIT_TIMEOUT),
					 "solving resumes once parameters are valid again");

		return ok;
	}
}
