// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <atomic>
#include <thread>
#include <juce_audio_processors/juce_audio_processors.h>
#include "core/Mailbox.hpp"
#include "models/Model.hpp"

namespace instrument
{
	// Background worker: watches the parameter tree, solves the GRM network on change
	// and posts the resulting model to the audio thread.
	class SolverThread
	{
	public:
		SolverThread(juce::AudioProcessorValueTreeState &apvts, Mailbox<Model> &box);
		~SolverThread();

		void setSampleRate(double sr) { sampleRate.store(sr); }

	private:
		void run();

		juce::AudioProcessorValueTreeState &tree;
		Mailbox<Model> &mailbox;
		std::atomic<bool> shouldStop{false};
		std::atomic<double> sampleRate{44100.0};
		std::thread worker;
	};
}
