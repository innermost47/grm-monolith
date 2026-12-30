// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/recording/TakeStream.h"
#include "core/recording/RecordingConstants.hpp"

namespace instrument
{
	TakeStream::TakeStream(std::unique_ptr<TakeReader> from, double sampleRate) : reader(std::move(from))
	{
		if (reader->rate() == sampleRate)
			return;
		resampler = std::make_unique<TakeResampler>(reader->rate(), sampleRate);
		source.setSize(recording::CHANNELS, recording::BLOCK);
	}

	int TakeStream::read(juce::AudioBuffer<float> &into, int frames)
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
}
