// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/recording/TakePeaks.h"

namespace instrument
{
	namespace
	{
		constexpr float FULL = 65535.0f;
		constexpr int FINE = 4; // peaks across what is asked, at the least: nothing spreads far from where it was
		constexpr int FINEST = 32; // frames, up to 96 kHz: the closest look has about as many under a pixel
	}

	TakePeaks::TakePeaks(std::unique_ptr<juce::AudioFormatReader> take)
		: juce::Thread("Take peaks"), reader(std::move(take)), frames(reader->lengthInSamples), least(FINEST * juce::jmax(1, juce::roundToInt(reader->sampleRate / 96000.0)))
	{
		for (auto &channel : levels)
			for (int level = 0; level < LEVELS; ++level)
				channel[static_cast<std::size_t>(level)].resize(static_cast<std::size_t>((frames + span(level) - 1) / span(level)));
		startThread(juce::Thread::Priority::low);
	}

	std::int64_t TakePeaks::span(int level) const
	{
		std::int64_t each = least;
		for (int i = 0; i < level; ++i)
			each *= STEP;
		return each;
	}

	// One peak of the coarsest level at a time: all those under it are whole when it is told.
	void TakePeaks::run()
	{
		const int block = static_cast<int>(span(LEVELS - 1)), pieces = 4;
		juce::AudioBuffer<float> read(recording::CHANNELS, block / pieces);
		for (std::int64_t at = 0; at < frames && !threadShouldExit(); at += block)
		{
			for (int p = 0; p < pieces; ++p)
			{
				const auto from = at + p * read.getNumSamples();
				const int some = static_cast<int>(juce::jmin<std::int64_t>(read.getNumSamples(), frames - from));
				if (some <= 0)
					break;
				reader->read(&read, 0, some, from, true, true);
				for (int c = 0; c < recording::CHANNELS; ++c)
					for (int i = 0; i < some; i += least)
						levels[static_cast<std::size_t>(c)][0][static_cast<std::size_t>((from + i) / least)] = static_cast<std::uint16_t>(FULL * juce::jmin(1.0f, read.getMagnitude(c, i, juce::jmin(least, some - i))));
			}
			for (auto &channel : levels)
				for (std::size_t level = 1; level < LEVELS; ++level)
				{
					const auto &fine = channel[level - 1];
					const auto first = static_cast<std::size_t>(at / span(static_cast<int>(level) - 1)), last = juce::jmin(fine.size(), first + static_cast<std::size_t>(block / span(static_cast<int>(level) - 1)));
					for (auto i = first; i < last; ++i)
						channel[level][i / STEP] = juce::jmax(channel[level][i / STEP], fine[i]);
				}
			known.store(juce::jmin<std::int64_t>(frames, at + block), std::memory_order_release);
		}
		reader.reset(); // the file is free: it can be renamed
	}

	float TakePeaks::highest(int channel, std::int64_t from, std::int64_t to) const
	{
		const auto end = juce::jmin(to, ready());
		from = juce::jmax<std::int64_t>(0, from);
		if (from >= end)
			return 0.0f;
		int level = 0;
		while (level + 1 < LEVELS && FINE * span(level + 1) <= to - from)
			++level;
		const auto &peaks = levels[static_cast<std::size_t>(channel)][static_cast<std::size_t>(level)];
		const auto each = span(level);
		std::uint16_t most = 0;
		for (auto i = from / each; i * each < end; ++i)
			most = juce::jmax(most, peaks[static_cast<std::size_t>(i)]);
		return static_cast<float>(most) / FULL;
	}
}
