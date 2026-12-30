// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/recording/TakePeaks.h"

namespace instrument
{
	namespace
	{
		constexpr int FINEST = 32; // frames, up to 96 kHz: the closest look has about as many under a pixel
	}

	TakePeaks::TakePeaks(std::unique_ptr<juce::AudioFormatReader> take)
		: juce::Thread("Take peaks"), reader(std::move(take)), frames(reader->lengthInSamples), least(FINEST * juce::jmax(1, juce::roundToInt(reader->sampleRate / 96000.0))), ladder(frames, least)
	{
		startThread(juce::Thread::Priority::low);
	}

	// One peak of the coarsest level at a time: all those under it are whole when it is told.
	void TakePeaks::run()
	{
		const int block = static_cast<int>(ladder.block()), pieces = 4;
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
						ladder.put(c, from + i, read.getMagnitude(c, i, juce::jmin(least, some - i)));
			}
			ladder.raise(at, juce::jmin<std::int64_t>(frames, at + block));
			known.store(juce::jmin<std::int64_t>(frames, at + block), std::memory_order_release);
		}
		reader.reset(); // the file is free: it can be renamed
	}
}
