// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>

namespace instrument
{
	// The height of the wave between its samples, found four times in each frame: a file whose samples hold can still go over once it is
	// heard. As ITU-R BS.1770 asks, with a longer filter.
	class TruePeak
	{
	public:
		static constexpr int TAPS = 24, BEHIND = TAPS / 2; // what it says of a frame waits for so many others
		TruePeak();
		// `sound` holds TAPS - 1 frames before the first. The i-th answer is about the frame i - BEHIND.
		void find(const float *sound, int frames, float *highest) const; // the higher of the two stays in `highest`
		float most() const { return bound; } // how much higher than its samples it can ever be

	private:
		static constexpr int BETWEEN = 3;
		std::array<std::array<float, TAPS>, BETWEEN> curves;
		float bound = 1.0f;
	};
}
