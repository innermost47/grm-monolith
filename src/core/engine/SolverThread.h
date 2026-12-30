// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <atomic>
#include <thread>
#include <memory>
#include "core/modules/ParameterSource.h"
#include "core/scenes/SceneSoundSolver.h"
#include "core/engine/TripleBuffer.hpp"
#include "models/mix/MixLevels.hpp"
#include "models/modules/Model.hpp"
#include "models/scenes/SceneModel.hpp"
#include "models/sequencer/SequencerData.h"
#include "models/modules/Settings.hpp"
#include "models/bodies/SolvedBodies.hpp"

namespace instrument
{
	// Background worker: polls the parameters, solves the GRM network when they or the sample rate
	// change, and publishes the resulting model to the audio thread through a triple buffer. While a pattern is shown and
	// another one is heard, it is the instrument of that one that is sent, and the window has the bodies of its own.
	// A failed solve publishes nothing, so the audio thread keeps the last valid model. With the sequencer, it also
	// stamps each model with the sound generation and solves the scenes' sounds ahead (SceneSoundSolver).
	class SolverThread
	{
	public:
		SolverThread(const ParameterSource &source, TripleBuffer<Model> &output, const SequencerData *sequencer = nullptr,
					 TripleBuffer<SceneModel> *sceneOutput = nullptr, TripleBuffer<SolvedBodies> *shown = nullptr,
					 TripleBuffer<MixLevels> *faders = nullptr);
		~SolverThread();

		SolverThread(const SolverThread &) = delete;
		SolverThread &operator=(const SolverThread &) = delete;

		void setSampleRate(double sr) { sampleRate.store(sr); }
		// Counts the turns of the worker: what was written before a turn began is solved when it ends.
		std::uint32_t turns() const { return finished.load(); }

	private:
		void run();
		// What was read of the knobs, whole: whose sound it is, and what is heard instead of it (KnobsHold).
		struct Reading
		{
			std::uint32_t generation = 0;
			int scene = -1;
			Lineup held, heard;
			std::uint32_t version = 0; // of the scene's sound, when another instrument of it is heard
			bool isHeard() const { return heard == held; }
		};
		void hear(Reading &reading) const;
		void compose(const Settings &settings, const Reading &reading, Settings &heard) const;
		void sendFaders(const Settings &settings, const Reading &reading, std::uint32_t rank);

		const ParameterSource &source;
		TripleBuffer<Model> &output;
		const SequencerData *sequencer;
		TripleBuffer<SolvedBodies> *shown; // the bodies alone, for the window
		TripleBuffer<MixLevels> *faders;   // when only they have moved: nothing to solve
		std::unique_ptr<SceneSoundSolver> sceneSounds;
		std::atomic<bool> shouldStop{false};
		std::atomic<double> sampleRate{0.0};
		std::atomic<std::uint32_t> finished{0};
		std::thread worker;
	};
}
