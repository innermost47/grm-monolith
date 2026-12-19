// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cstddef>
#include <vector>

namespace grmtest
{
	// Energy (dB) of interleaved stereo samples through a 24 dB/oct Butterworth filter (a second-order section
	// applied twice), over frames [firstFrame, lastFrame) (lastFrame 0 = to the end).
	class BandEnergy
	{
	public:
		enum class Band
		{
			Below,
			Above
		};

		// Hann-windowed Goertzel bins, left channel, interval in seconds.
		static double spectrumDb(const std::vector<float> &out, double rate, double start, double duration, double low, double high);
		static double db(const std::vector<float> &samples, double sampleRate, Band band, double cutoffHz,
						 std::size_t firstFrame = 0, std::size_t lastFrame = 0);
		// Energy (dB) of the whole signal over the same frames.
		static double totalDb(const std::vector<float> &samples, std::size_t firstFrame = 0, std::size_t lastFrame = 0);
	};
}
