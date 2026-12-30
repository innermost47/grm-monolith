// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/recording/TakePlayer.h"
#include "core/recording/RecordingConstants.hpp"
#include "core/recording/TakeLibrary.h"

namespace instrument
{
	namespace
	{
		constexpr int PATIENCE = 40; // times EVERY_MS: longer than any block, an audio thread that says nothing is not running
		constexpr int MARGIN = 4;	 // frames: the steps of a glide do not add up to exactly one
	}

	TakePlayer::TakePlayer()
		: juce::Thread("Take player"), source(recording::CHANNELS, recording::BLOCK), made(recording::CHANNELS, recording::BLOCK) {}
	TakePlayer::~TakePlayer() { stopThread(-1); }

	void TakePlayer::prepare(double sampleRate)
	{
		if (rate.exchange(sampleRate) != sampleRate && playing() != juce::File())
			stop();
	}

	void TakePlayer::play(const juce::File &take)
	{
		{
			const std::lock_guard lock(guard);
			wanted = take;
			asked.fetch_add(1);
		}
		if (!isThreadRunning())
			startThread(juce::Thread::Priority::high);
		notify();
	}

	void TakePlayer::stop()
	{
		if (isThreadRunning())
			play({});
	}

	void TakePlayer::release()
	{
		if (!isThreadRunning())
			return;
		stop();
		const auto mine = asked.load();
		for (int i = 0; i < 2 * PATIENCE && done.load() != mine; ++i)
			juce::Thread::sleep(recording::EVERY_MS);
	}

	juce::File TakePlayer::playing() const
	{
		const std::lock_guard lock(guard);
		return wanted;
	}

	void TakePlayer::run()
	{
		while (!threadShouldExit())
		{
			juce::File take;
			bool fresh = false;
			{
				const std::lock_guard lock(guard);
				if ((fresh = answered != asked.load()))
				{
					answered = asked.load();
					take = wanted;
				}
			}
			if (fresh)
			{
				silence();
				open(take);
				done.store(answered);
				continue;
			}
			if (fill())
				continue;
			if (reader != nullptr && finished.load() && quiet.load())
			{
				const std::lock_guard lock(guard);
				if (answered == asked.load())
				{
					wanted = juce::File();
					reader.reset(); // its file is free again
				}
			}
			wait(recording::EVERY_MS);
		}
		silence();
	}

	void TakePlayer::silence()
	{
		gate.store(false);
		for (int i = 0; i < PATIENCE && !quiet.load(); ++i)
			juce::Thread::sleep(recording::EVERY_MS);
		closed.store(true);
		while (inside.load())
			juce::Thread::yield();
		quiet.store(true);
	}

	void TakePlayer::open(const juce::File &take)
	{
		reader.reset();
		gain = 0.0f;
		heard.store(0);
		next = 0;
		over = false;
		finished.store(false);
		resampler.reset();
		const double at = rate.load();
		if (take != juce::File() && at > 0.0)
			reader = TakeLibrary::reader(take);
		if (reader == nullptr || reader->sampleRate <= 0.0)
		{
			reader.reset();
			const std::lock_guard lock(guard);
			if (answered == asked.load())
				wanted = juce::File();
			return;
		}
		if (reader->sampleRate != at)
			resampler = std::make_unique<TakeResampler>(reader->sampleRate, at);
		const int ahead = juce::jmax(4 * recording::BLOCK, juce::roundToInt(recording::AHEAD_SECONDS * at));
		ring.setSize(recording::CHANNELS, ahead);
		fifo.setTotalSize(ahead);
		fifo.reset();
		while (!finished.load() && fifo.getNumReady() < ahead / 2 && !threadShouldExit())
			fill();
		quiet.store(false);
		closed.store(false);
		gate.store(true);
	}

	bool TakePlayer::fill()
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

	int TakePlayer::produce(juce::AudioBuffer<float> &into, int frames)
	{
		const auto read = [this](juce::AudioBuffer<float> &to, int most)
		{
			const int some = static_cast<int>(juce::jlimit<juce::int64>(0, most, reader->lengthInSamples - next));
			if (some > 0)
				reader->read(&to, 0, some, next, true, true);
			next += some;
			return some;
		};
		if (resampler == nullptr)
			return read(into, frames);
		int done = 0;
		while ((done += resampler->make(into, done, frames - done)) < frames && !over)
		{
			if (const int some = read(source, recording::BLOCK); some > 0)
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

	void TakePlayer::render(float *left, float *right, int frames)
	{
		inside.store(true);
		if (!closed.load())
		{
			// It leaves while there is still something to leave with: at its end, when it is stopped, when the disk is late.
			const int steps = juce::jmax(1, juce::roundToInt(recording::GLIDE_SECONDS * rate.load())), glide = steps + MARGIN;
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
					heard.fetch_add(some);
			}
			quiet.store(gain <= 0.0f && (!gate.load() || (finished.load() && ready <= glide)));
		}
		inside.store(false);
	}
}
