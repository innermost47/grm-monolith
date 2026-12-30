// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include "core/recording/PeakLadder.h"
#include "models/recording/TakeProgram.hpp"

namespace instrument
{
	// The shape of a take once it is evened out and brought to its loudness, without its fades: they move under the hand, and are drawn
	// at once. It is told by the frames of the recording: what is cut elsewhere does not move it. Made once, then only read.
	class FinishedPeaks
	{
	public:
		FinishedPeaks(std::shared_ptr<const TakeProgram> program, std::int64_t recorded);
		// What is heard, in its order, with the gain that each frame was given.
		void add(const float *left, const float *right, const float *gains, int frames);
		void close(float more); // nothing more comes; it is all that much louder

		// Over 1 where only a fade keeps it under the full scale; none when that stretch was not heard then. `bare`: what was recorded there.
		float highest(int channel, std::int64_t from, std::int64_t to, float bare) const;

	private:
		const int each; // frames under a peak: as few as its length allows, for the strokes to be seen from close
		const std::shared_ptr<const TakeProgram> program;
		const std::int64_t length;
		PeakLadder ladder;
		std::vector<float> gains, tops; // under each peak: the gain where it is the highest
		float more = 1.0f;
		std::size_t part = 0;
		std::int64_t at = 0, start = 0; // in what is heard: the next frame, and where its part begins
	};
}
