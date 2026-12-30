// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/recording/MasterFeed.h"
#include <thread>
#include "core/recording/RecordingConstants.hpp"

namespace instrument
{
	void MasterFeed::open(double sampleRate)
	{
		jassert(!isOpen());
		const int frames = juce::roundToInt(recording::FEED_SECONDS * sampleRate);
		ring.setSize(recording::CHANNELS, frames);
		fifo.setTotalSize(frames);
		fifo.reset();
		missed.store(0);
		taken = 0;
		bars.begin(sampleRate);
		taking.store(true);
	}

	void MasterFeed::close()
	{
		taking.store(false);
		while (inside.load()) // one block, at the most
			std::this_thread::yield();
	}

	void MasterFeed::push(const float *left, const float *right, int frames, const BarPlace &place)
	{
		inside.store(true);
		if (taking.load())
		{
			// All of the block or none of it: a hole is counted, never hidden.
			if (fifo.getFreeSpace() < frames)
				missed.fetch_add(frames, std::memory_order_relaxed);
			else
			{
				bars.pass(place, taken);
				taken += frames;
				const auto room = fifo.write(frames);
				for (int c = 0; c < recording::CHANNELS; ++c)
				{
					const float *from = c == 1 && right != nullptr ? right : left;
					juce::FloatVectorOperations::copy(ring.getWritePointer(c, room.startIndex1), from, room.blockSize1);
					if (room.blockSize2 > 0)
						juce::FloatVectorOperations::copy(ring.getWritePointer(c, room.startIndex2), from + room.blockSize1, room.blockSize2);
				}
			}
		}
		inside.store(false);
	}

	int MasterFeed::pull(juce::AudioBuffer<float> &into)
	{
		const auto place = fifo.read(into.getNumSamples());
		for (int c = 0; c < recording::CHANNELS; ++c)
		{
			if (place.blockSize1 > 0)
				into.copyFrom(c, 0, ring, c, place.startIndex1, place.blockSize1);
			if (place.blockSize2 > 0)
				into.copyFrom(c, place.blockSize1, ring, c, place.startIndex2, place.blockSize2);
		}
		return place.blockSize1 + place.blockSize2;
	}
}
