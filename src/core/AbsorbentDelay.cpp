// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/AbsorbentDelay.h"
#include <algorithm>

namespace instrument
{
	void AbsorbentDelay::prepare(int capacity, double minLength)
	{
		buffer.prepare(std::max(capacity, static_cast<int>(minLength)));
		shortest = minLength;
		reset(minLength, 0.0);
	}

	void AbsorbentDelay::reset(double length, double lossGain)
	{
		buffer.clear();
		filter.reset();
		settle(length, lossGain);
	}

	void AbsorbentDelay::settle(double length, double lossGain)
	{
		smoothedLength.snap(length);
		smoothedGain.snap(lossGain);
	}

	double AbsorbentDelay::read(double length, const LineLoss &loss)
	{
		const double target = std::clamp(length, shortest, buffer.longest());
		const double at = smoothedLength.toward(target, ROOM_LINE_LENGTH_SMOOTHING);
		return smoothedGain.toward(loss.gain, ROOM_LOSS_SMOOTHING) * filter.process(buffer.read(at), loss.pole, loss.eq);
	}

	void AbsorbentDelay::write(double x)
	{
		buffer.write(x);
	}
}
