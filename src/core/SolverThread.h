// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <atomic>
#include <thread>
#include <memory>
#include "core/ParameterSource.h"
#include "core/PatternSoundSolver.h"
#include "core/TripleBuffer.hpp"
#include "models/Model.hpp"
#include "models/PatternModel.hpp"
#include "models/SequencerData.h"
#include "models/SolvedBodies.hpp"

namespace instrument
{
	// Background worker: polls the parameters, solves the GRM network when they or the sample rate
	// change, and publishes the resulting model to the audio thread through a triple buffer.
	// A failed solve publishes nothing, so the audio thread keeps the last valid model. With the sequencer, it also
	// stamps each model with the sound generation and solves the patterns' sounds ahead (PatternSoundSolver).
	class SolverThread
	{
	public:
		SolverThread(const ParameterSource &source, TripleBuffer<Model> &output, const SequencerData *sequencer = nullptr,
					 TripleBuffer<PatternModel> *patternOutput = nullptr, TripleBuffer<SolvedBodies> *shown = nullptr);
		~SolverThread();

		SolverThread(const SolverThread &) = delete;
		SolverThread &operator=(const SolverThread &) = delete;

		void setSampleRate(double sr) { sampleRate.store(sr); }

	private:
		void run();

		const ParameterSource &source;
		TripleBuffer<Model> &output;
		const SequencerData *sequencer;
		TripleBuffer<SolvedBodies> *shown; // the bodies alone, for the window
		std::unique_ptr<PatternSoundSolver> patternSounds;
		std::atomic<bool> shouldStop{false};
		std::atomic<double> sampleRate{0.0};
		std::thread worker;
	};
}
