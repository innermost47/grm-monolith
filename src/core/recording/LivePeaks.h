// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <atomic>
#include <juce_audio_basics/juce_audio_basics.h>
#include "core/recording/RecordingConstants.hpp"

namespace instrument
{
	// The last seconds of a take, for the eye. One thread writes, the window reads.
	class LivePeaks
	{
	public:
		explicit LivePeaks(double sampleRate) : each(juce::jmax(1, juce::roundToInt(sampleRate / recording::PEAKS_PER_SECOND))) {}

		void add(const juce::AudioBuffer<float> &block, int frames)
		{
			for (int at = 0; at < frames;)
			{
				const int some = juce::jmin(frames - at, each - filled);
				for (int c = 0; c < recording::CHANNELS; ++c)
					highest[static_cast<std::size_t>(c)] = juce::jmax(highest[static_cast<std::size_t>(c)], block.getMagnitude(c, at, some));
				at += some;
				if ((filled += some) < each)
					continue;
				const int place = written.load(std::memory_order_relaxed);
				for (std::size_t c = 0; c < highest.size(); ++c)
					kept[c][static_cast<std::size_t>(place % recording::PEAKS)].store(std::exchange(highest[c], 0.0f), std::memory_order_relaxed);
				written.store(place + 1, std::memory_order_release);
				filled = 0;
			}
		}

		int count() const { return written.load(std::memory_order_acquire); }
		// The one that came as number `index`, 0 for one that is too old or yet to come.
		float at(int channel, int index) const
		{
			const int now = count();
			return index < 0 || index >= now || index <= now - recording::PEAKS ? 0.0f : kept[static_cast<std::size_t>(channel)][static_cast<std::size_t>(index % recording::PEAKS)].load(std::memory_order_relaxed);
		}

	private:
		const int each; // frames under one peak
		int filled = 0;
		std::array<float, recording::CHANNELS> highest{};
		std::array<std::array<std::atomic<float>, recording::PEAKS>, recording::CHANNELS> kept{};
		std::atomic<int> written{0};
	};
}
