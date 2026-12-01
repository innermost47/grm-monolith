// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <atomic>
#include <thread>
#include "core/ParameterSource.h"
#include "core/TripleBuffer.hpp"
#include "models/Model.hpp"

namespace instrument
{
	// Background worker: polls the parameters, solves the GRM network when they or the sample rate
	// change, and publishes the resulting model to the audio thread through a triple buffer.
	// A failed solve publishes nothing, so the audio thread keeps the last valid model.
	class SolverThread
	{
	public:
		SolverThread(const ParameterSource &source, TripleBuffer<Model> &output);
		~SolverThread();

		SolverThread(const SolverThread &) = delete;
		SolverThread &operator=(const SolverThread &) = delete;

		void setSampleRate(double sr) { sampleRate.store(sr); }

	private:
		void run();

		const ParameterSource &source;
		TripleBuffer<Model> &output;
		std::atomic<bool> shouldStop{false};
		std::atomic<double> sampleRate{0.0};
		std::thread worker;
	};
}
