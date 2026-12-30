// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <atomic>
#include <juce_audio_formats/juce_audio_formats.h>
#include "core/recording/PeakLadder.h"

namespace instrument
{
	// The shape of a whole take, read once on a thread of its own and drawn while it comes, at any distance.
	class TakePeaks final : private juce::Thread
	{
	public:
		explicit TakePeaks(std::unique_ptr<juce::AudioFormatReader> take);
		~TakePeaks() override { stopThread(-1); }

		std::int64_t ready() const { return known.load(std::memory_order_acquire); } // frames, from the start
		bool isWhole() const { return ready() >= frames; }
		// The highest between two frames, 0..1; nothing beyond what was read.
		float highest(int channel, std::int64_t from, std::int64_t to) const { return ladder.highest(channel, from, juce::jmin(to, ready())); }

	private:
		void run() override;

		std::unique_ptr<juce::AudioFormatReader> reader;
		const std::int64_t frames;
		const int least; // frames under the finest peak
		PeakLadder ladder;
		std::atomic<std::int64_t> known{0};
	};
}
