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
		constexpr int FIRST = 4;	 // blocks that wait before it is heard; the others come while it plays
	}

	TakeDeck::TakeDeck() : source(recording::CHANNELS, recording::BLOCK), made(recording::CHANNELS, recording::BLOCK) {}

	void TakeDeck::open(std::unique_ptr<TakeReader> take, double sampleRate)
	{
		close();
		gain = 0.0f;
		passed.store(0);
		over = false;
		finished.store(false);
		rate = sampleRate;
		reader = std::move(take);
		resampler = reader->rate() != rate ? std::make_unique<TakeResampler>(reader->rate(), rate) : nullptr;
		const int ahead = juce::jmax(2 * FIRST * recording::BLOCK, juce::roundToInt(recording::AHEAD_SECONDS * rate));
		ring.setSize(recording::CHANNELS, ahead);
		fifo.setTotalSize(ahead);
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
		reader.reset();
	}

	bool TakeDeck::fill()
	{
		if (reader == nullptr || finished.load() || fifo.getFreeSpace() < recording::BLOCK)
			return false;
		const int some = produce(made, recording::BLOCK);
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

	int TakeDeck::produce(juce::AudioBuffer<float> &into, int frames)
	{
		if (resampler == nullptr)
			return reader->read(into, frames);
		int done = 0;
		while ((done += resampler->make(into, done, frames - done)) < frames && !over)
		{
			if (const int some = reader->read(source, recording::BLOCK); some > 0)
				resampler->feed(source, some);
			else
			{
				resampler->finish();
				over = true;
				done += resampler->make(into, done, frames - done);
			}
		}
		return done;
	}

	void TakeDeck::render(float *left, float *right, int frames)
	{
		inside.store(true);
		if (!shut.load())
		{
			// It leaves while there is still something to leave with: at its end, when it is stopped, when the disk is late.
			const int steps = juce::jmax(1, juce::roundToInt(recording::GLIDE_SECONDS * rate)), glide = steps + MARGIN;
			const float step = 1.0f / static_cast<float>(steps);
			int ready = fifo.getNumReady();
			const int some = juce::jmin(frames, ready);
			if (some > 0)
			{
				const auto place = fifo.read(some);
				const bool open = gate.load();
				for (int i = 0; i < some; ++i, --ready)
				{
					const int from = i < place.blockSize1 ? place.startIndex1 + i : place.startIndex2 + i - place.blockSize1;
					gain = open && ready > glide ? juce::jmin(1.0f, gain + step) : juce::jmax(0.0f, gain - step);
					left[i] += gain * ring.getSample(0, from);
					if (right != nullptr)
						right[i] += gain * ring.getSample(1, from);
				}
				if (gain > 0.0f || (open && ready > glide))
					passed.fetch_add(some);
			}
			quiet.store(gain <= 0.0f && (!gate.load() || (finished.load() && ready <= glide)));
		}
		inside.store(false);
	}
}
