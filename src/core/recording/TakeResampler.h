// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include <juce_audio_basics/juce_audio_basics.h>

namespace instrument
{
	// Brings a take to another rate: a band-limited interpolation (a sinc under a Kaiser window), that lets nothing through above half
	// of the lower rate. Its place in the take is a whole number and an exact fraction: an hour later it has not drifted.
	class TakeResampler
	{
	public:
		TakeResampler(double from, double to);

		void feed(const juce::AudioBuffer<float> &more, int frames);
		void finish(); // nothing more comes: its last frames can be made
		int make(juce::AudioBuffer<float> &into, int start, int most); // how many it could make with what it was fed

	private:
		static constexpr int PHASES = 1024;			  // of the curve, a straight line between two of them
		static constexpr double HALF = 64.0;		  // zeros of the sinc on each side, at the lower rate
		static constexpr double SHAPE = 10.06;		  // of Kaiser's window: 100 dB below, for a slope of a twentieth of the rate
		static constexpr double EDGE = 0.95;		  // the middle of that slope, as a part of half the lower rate
		void append(const juce::AudioBuffer<float> *more, int frames);
		void drop(); // what is behind for good

		juce::int64 step, parts; // each frame made moves by step / parts frames of the take
		int reach;				 // frames of the take on each side
		std::vector<float> curve; // (PHASES + 1) rows of 2 * reach
		juce::AudioBuffer<float> held;
		int count = 0, place = 0;	// frames held, and the one before the frame to make
		juce::int64 beyond = 0;		// parts after it
		juce::int64 left = 0;		// parts of the take that are fed and not passed yet
	};
}
