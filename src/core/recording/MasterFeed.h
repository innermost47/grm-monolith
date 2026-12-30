// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <atomic>
#include <cstdint>
#include <juce_audio_basics/juce_audio_basics.h>
#include "core/recording/BarWatch.h"

namespace instrument
{
	// What leaves the master, on its way to a file. The audio thread pushes and never waits; the thread of the file pulls.
	class MasterFeed
	{
	public:
		void open(double sampleRate); // while it is closed
		void close();				  // once back, nothing more comes in
		bool isOpen() const { return taking.load(); }

		void push(const float *left, const float *right, int frames, const BarPlace &place = {}); // audio thread; `right` is null for a mono output
		int pull(juce::AudioBuffer<float> &into);					  // up to its size; how many frames came
		std::int64_t lost() const { return missed.load(std::memory_order_relaxed); } // frames the disk was too late for
		const TakeTempo &tempo() const { return bars.tempo(); } // of what came in, once it is closed

	private:
		juce::AbstractFifo fifo{1};
		juce::AudioBuffer<float> ring;
		std::atomic<bool> taking{false}, inside{false};
		std::atomic<std::int64_t> missed{0};
		std::int64_t taken = 0; // audio thread, with the bars
		BarWatch bars;
	};
}
