// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/room/GlidingTap.h"
#include <algorithm>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	void GlidingTap::reset(const ImageTap &tap)
	{
		length.snap(tap.length);
		gainLeft.snap(tap.gainLeft);
		gainRight.snap(tap.gainRight);
		airPole.snap(tap.airPole);
		air.reset();
	}

	void GlidingTap::accumulate(const DelayBuffer &delay, const ImageTap &tap, ClassSums &left, ClassSums &right)
	{
		const double at = length.toward(std::clamp(tap.length, 1.0, delay.longest()));
		const double heard = air.process(delay.read(at), airPole.toward(tap.airPole, ROOM_LOSS_SMOOTHING));
		left[tap.reflection] += gainLeft.toward(tap.gainLeft, ROOM_LOSS_SMOOTHING) * heard;
		right[tap.reflection] += gainRight.toward(tap.gainRight, ROOM_LOSS_SMOOTHING) * heard;
	}
}
