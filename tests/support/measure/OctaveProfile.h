// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cstddef>
#include <vector>

namespace grmtest
{
	// Octave-band levels (dB) of interleaved stereo samples over a window of frames, and how far two profiles are
	// heard apart: the change of overall level, or of spectral shape (the bands' level changes once the overall
	// change is taken out, root mean square over the bands that carry the sound).
	class OctaveProfile
	{
	public:
		OctaveProfile(const std::vector<float> &samples, double sampleRate, std::size_t firstFrame, std::size_t lastFrame);

		// The larger of the overall level change and the spectral shape change, in dB.
		static double difference(const OctaveProfile &a, const OctaveProfile &b);

	private:
		double total = 0.0;
		std::vector<double> bands;
	};
}
