// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/recording/TakeDeck.h"
#include <thread>
#include "core/recording/RecordingConstants.hpp"

namespace instrument
{
	namespace
	{
		constexpr int PATIENCE = 40; // times EVERY_MS: longer than any block, an audio thread that says nothing is not running
		constexpr int MARGIN = 4;	 // frames: the steps of a glide do not add up to exactly one
		constexpr int CHUNK = 512;	 // frames
		constexpr int FIRST = 4;	 // blocks that wait before it is heard; the others come while it plays
	}

	TakeDeck::TakeDeck() : made(recording::CHANNELS, recording::BLOCK), heardNow(recording::CHANNELS, CHUNK) {}

	void TakeDeck::open(std::unique_ptr<TakeReader> take, double sampleRate, const FinishSettings &finish)
	{
		close();
		gain = 0.0f;
		passed.store(0);
		finished.store(false);
		rate = sampleRate;
		stream = std::make_unique<TakeStream>(std::move(take), rate);
		polish(finish);
		finisher.prepare(rate);
		finisher.set(finish, true);
		ahead = behind = finisher.latency();
		const int room = juce::jmax(2 * FIRST * recording::BLOCK, juce::roundToInt(recording::AHEAD_SECONDS * rate));
		ring.setSize(recording::CHANNELS, room);
		fifo.setTotalSize(room);
		fifo.reset();
		for (int i = 0; i < FIRST; ++i)
			fill();
	}

	void TakeDeck::close()
	{
		gate.store(false);
		for (int i = 0; i < PATIENCE && !quiet.load(); ++i)
			juce::Thread::sleep(recording::EVERY_MS);
		shut.store(true);
		while (inside.load())
			std::this_thread::yield();
		quiet.store(true);
		stream.reset();
	}

	void TakeDeck::polish(const FinishSettings &finish)
	{
		touch[0].store(finish.compress);
		touch[1].store(finish.level);
		touch[2].store(finish.gain);
		touch[3].store(finish.ceiling);
	}

	bool TakeDeck::fill()
	{
		if (stream == nullptr || finished.load() || fifo.getFreeSpace() < recording::BLOCK)
			return false;
		int some = stream->read(made, recording::BLOCK);
		if (const int silence = juce::jmin(behind, recording::BLOCK - some); silence > 0) // its end: what is still inside comes out
		{
			for (int c = 0; c < recording::CHANNELS; ++c)
				made.clear(c, some, silence);
			some += silence;
			behind -= silence;
		}
		const auto place = fifo.write(some);
		for (int c = 0; c < recording::CHANNELS; ++c)
		{
			if (place.blockSize1 > 0)
				ring.copyFrom(c, place.startIndex1, made, c, 0, place.blockSize1);
			if (place.blockSize2 > 0)
				ring.copyFrom(c, place.startIndex2, made, c, place.blockSize1, place.blockSize2);
		}
		if (some < recording::BLOCK)
			finished.store(true);
		return true;
	}

	int TakeDeck::pull(int frames)
	{
		const int some = juce::jmin(frames, CHUNK, fifo.getNumReady());
		const auto place = fifo.read(some);
		for (int c = 0; c < recording::CHANNELS; ++c)
		{
			if (place.blockSize1 > 0)
				heardNow.copyFrom(c, 0, ring, c, place.startIndex1, place.blockSize1);
			if (place.blockSize2 > 0)
				heardNow.copyFrom(c, place.blockSize1, ring, c, place.startIndex2, place.blockSize2);
		}
		finisher.process(heardNow.getWritePointer(0), heardNow.getWritePointer(1), some);
		return some;
	}

	void TakeDeck::render(float *left, float *right, int frames)
	{
		inside.store(true);
		if (!shut.load())
		{
			// It leaves while there is still something to leave with: at its end, when it is stopped, when the disk is late.
			const int steps = juce::jmax(1, juce::roundToInt(recording::GLIDE_SECONDS * rate)), glide = steps + MARGIN;
			const float step = 1.0f / static_cast<float>(steps);
			finisher.set(polished(), false);
			for (int some = 1; ahead > 0 && some > 0; ahead -= some)
				some = pull(ahead);
			const auto *heardLeft = heardNow.getReadPointer(0), *heardRight = heardNow.getReadPointer(1);
			for (int done = 0, some = 0; done < frames && ahead == 0 && (some = pull(frames - done)) > 0; done += some)
			{
				int ready = fifo.getNumReady() + some;
				const bool open = gate.load();
				for (int i = 0; i < some; ++i, --ready)
				{
					gain = open && ready > glide ? juce::jmin(1.0f, gain + step) : juce::jmax(0.0f, gain - step);
					left[done + i] += gain * heardLeft[i];
					if (right != nullptr)
						right[done + i] += gain * heardRight[i];
				}
				if (gain > 0.0f || (open && ready > glide))
					passed.fetch_add(some);
			}
			quiet.store(gain <= 0.0f && (!gate.load() || (finished.load() && fifo.getNumReady() <= glide)));
		}
		inside.store(false);
	}
}
