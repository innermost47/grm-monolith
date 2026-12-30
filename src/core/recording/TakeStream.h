// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/recording/TakeReader.h"
#include "core/recording/TakeResampler.h"

namespace instrument
{
	// A take as its program says, at the rate that is asked for.
	class TakeStream
	{
	public:
		TakeStream(std::unique_ptr<TakeReader> reader, double sampleRate);
		int read(juce::AudioBuffer<float> &into, int frames); // fewer at its end

	private:
		std::unique_ptr<TakeReader> reader;
		std::unique_ptr<TakeResampler> resampler; // none when the take has that rate
		juce::AudioBuffer<float> source;
		bool over = false; // all of it was read
	};
}
