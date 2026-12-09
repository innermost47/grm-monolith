// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/AbsorbentDelay.h"
#include <algorithm>

namespace instrument
{
	void AbsorbentDelay::prepare(int capacity, double minLength)
	{
		buffer.assign(static_cast<size_t>(std::max(capacity, static_cast<int>(minLength)) + ROOM_LINE_MARGIN), 0.0);
		shortest = minLength;
		reset(minLength, 0.0);
	}

	void AbsorbentDelay::reset(double length, double lossGain)
	{
		std::fill(buffer.begin(), buffer.end(), 0.0);
		pos = 0;
		smoothedLength = length;
		smoothedGain = lossGain;
		filter.reset();
	}

	double AbsorbentDelay::read(double length, const LineLoss &loss)
	{
		const int size = static_cast<int>(buffer.size());
		const double target = std::clamp(length, shortest, static_cast<double>(size - 2));
		smoothedLength += ROOM_LINE_LENGTH_SMOOTHING * (target - smoothedLength);

		const int whole = static_cast<int>(smoothedLength);
		const double frac = smoothedLength - whole;
		int r1 = pos - whole;
		if (r1 < 0)
			r1 += size;
		const int r2 = r1 == 0 ? size - 1 : r1 - 1;
		const double tap = buffer[static_cast<size_t>(r1)] * (1.0 - frac) + buffer[static_cast<size_t>(r2)] * frac;

		smoothedGain += ROOM_LOSS_SMOOTHING * (loss.gain - smoothedGain);
		return smoothedGain * filter.process(tap, loss.pole, loss.eq);
	}

	void AbsorbentDelay::write(double x)
	{
		buffer[static_cast<size_t>(pos)] = x;
		pos = (pos + 1) % static_cast<int>(buffer.size());
	}
}
