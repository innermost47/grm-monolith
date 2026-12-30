// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/engine/SolverThreadTest.h"
#include <chrono>
#include <cstdio>
#include <functional>
#include <limits>
#include <memory>
#include <thread>
#include "core/bodies/NetworkSolver.h"
#include "core/modules/ParameterRegistry.h"
#include "core/engine/SolverThread.h"
#include "core/engine/TripleBuffer.hpp"
#include "models/bodies/ExciterType.hpp"
#include "support/stage/FakeParameterSource.h"
#include "support/measure/RoomComparison.h"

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

		bool sameRoom(const instrument::Model &a, const instrument::Model &b) { return RoomComparison::same(a.room, b.room); }

		bool expect(bool condition, const char *message)
		{
			std::printf("[%s] %s\n", condition ? "PASS" : "FAIL", message);
			return condition;
		}
	}

	bool SolverThreadTest::run()
	{
		// A model is over 100 KB and the exchange holds three: on the stack they overflow Windows' 1 MB.
		FakeParameterSource source;
		const auto exchangeOwner = std::make_unique<instrument::TripleBuffer<instrument::Model>>();
		auto &exchange = *exchangeOwner;
		instrument::SolverThread solver(source, exchange);
		const auto receivedOwner = std::make_unique<instrument::Model>();
		auto &received = *receivedOwner;
		bool ok = true;

		auto expectedFor = [&](double rate)
		{
			auto expected = std::make_unique<instrument::Model>();
			instrument::NetworkSolver::solve(instrument::ParameterRegistry::snapshot(source), rate, *expected);
			return expected;
		};

		ok &= expect(!waitForModel(exchange, received, [](const auto &) { return true; }, QUIET_PERIOD),
					 "no model is published before a sample rate is known");

		solver.setSampleRate(48000.0);
		ok &= expect(waitForModel(exchange, received, [](const auto &m) { return m.solvedSampleRate == 48000.0; }, WAIT_TIMEOUT) &&
						 sameRoom(received, *expectedFor(48000.0)),
					 "initial model is solved at 48 kHz");

		solver.setSampleRate(96000.0);
		ok &= expect(waitForModel(exchange, received, [](const auto &m) { return m.solvedSampleRate == 96000.0; }, WAIT_TIMEOUT) &&
						 sameRoom(received, *expectedFor(96000.0)),
					 "sample-rate change triggers a re-solve at 96 kHz without any parameter change");

		source.set("coup_room", 30.0f);
		ok &= expect(waitForModel(exchange, received, [&](const auto &m) { return sameRoom(m, *expectedFor(96000.0)); }, WAIT_TIMEOUT),
					 "parameter change triggers a re-solve");

		source.set("m1_thickness", std::numeric_limits<float>::quiet_NaN());
		ok &= expect(!waitForModel(exchange, received, [](const auto &) { return true; }, QUIET_PERIOD),
					 "an unsolvable parameter set publishes nothing (audio keeps the last valid model)");

		source.set("m1_thickness", 0.002f);
		ok &= expect(waitForModel(exchange, received, [](const auto &m) { return m.modules[0].thickness == 0.002f; }, WAIT_TIMEOUT),
					 "solving resumes once parameters are valid again");

		{
			// Two selectors written a few milliseconds apart, as a preset is.
			source.set("m1_geom", static_cast<float>(instrument::GEOM_BELL));
			std::this_thread::sleep_for(std::chrono::milliseconds(3));
			source.set("m1_exciter", static_cast<float>(instrument::ExciterBow));
			bool mixed = false;
			ok &= waitForModel(exchange, received, [&](const auto &m)
							   {
								   const bool geom = m.modules[0].geom == instrument::GEOM_BELL, exciter = m.modules[0].exciter == instrument::ExciterBow;
								   mixed |= geom != exciter;
								   return geom && exciter;
							   }, WAIT_TIMEOUT);
			ok &= expect(!mixed, "a preset written one parameter at a time is solved once, never half loaded");
		}

		{
			const auto models = std::make_unique<instrument::TripleBuffer<instrument::Model>>();
			instrument::TripleBuffer<instrument::MixLevels> faders;
			FakeParameterSource desk;
			instrument::SolverThread light(desk, *models, nullptr, nullptr, nullptr, &faders);
			light.setSampleRate(48000.0);
			ok &= waitForModel(*models, received, [](const auto &) { return true; }, WAIT_TIMEOUT);
			desk.set("m2_out_mix", 0.61f);
			desk.set("coup_level", -7.0f);
			const auto rank = received.rank;
			const bool solved = waitForModel(*models, received, [](const auto &) { return true; }, QUIET_PERIOD);
			const auto *moved = faders.consume();
			ok &= expect(!solved && moved != nullptr && moved->places[1] == 0.61f && moved->master == -7.0 && moved->rank > rank,
						 "faders that move alone are sent as they are, and nothing is solved");
			desk.set("m2_size", 0.7f);
			ok &= expect(waitForModel(*models, received, [&](const auto &m) { return m.modules[1].size == 0.7f; }, WAIT_TIMEOUT) &&
							 received.modules[1].outMix == 0.61f && received.rank > moved->rank,
						 "the next model has them");
		}

		return ok;
	}
}
