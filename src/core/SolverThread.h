// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <atomic>
#include <thread>
#include <memory>
#include "core/ParameterSource.h"
#include "core/PatternSoundSolver.h"
#include "core/TripleBuffer.hpp"
#include "models/MixLevels.hpp"
#include "models/Model.hpp"
#include "models/PatternModel.hpp"
#include "models/SequencerData.h"
#include "models/Settings.hpp"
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
					 TripleBuffer<PatternModel> *patternOutput = nullptr, TripleBuffer<SolvedBodies> *shown = nullptr,
					 TripleBuffer<MixLevels> *faders = nullptr);
		~SolverThread();

		SolverThread(const SolverThread &) = delete;
		SolverThread &operator=(const SolverThread &) = delete;

		void setSampleRate(double sr) { sampleRate.store(sr); }
		// Counts the turns of the worker: what was written before a turn began is solved when it ends.
		std::uint32_t turns() const { return finished.load(); }

	private:
		void run();
		void sendFaders(const Settings &settings, std::uint32_t generation, std::uint32_t rank);

		const ParameterSource &source;
		TripleBuffer<Model> &output;
		const SequencerData *sequencer;
		TripleBuffer<SolvedBodies> *shown; // the bodies alone, for the window
		TripleBuffer<MixLevels> *faders;   // when only they have moved: nothing to solve
		std::unique_ptr<PatternSoundSolver> patternSounds;
		std::atomic<bool> shouldStop{false};
		std::atomic<double> sampleRate{0.0};
		std::atomic<std::uint32_t> finished{0};
		std::thread worker;
	};
}
