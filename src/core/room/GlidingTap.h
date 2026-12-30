// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/room/DelayBuffer.h"
#include "core/room/GlidingLength.h"
#include "core/engine/GlidingValue.h"
#include "core/room/OnePoleLowpass.h"
#include "models/room/ImageTap.hpp"
#include "models/room/ReflectionClass.hpp"

namespace instrument
{
	// One image source heard on its module's delay: read at its gliding length, through the air's one-pole low-pass,
	// split over the two outputs by its gliding gains, and summed with the other reflections of its class.
	class GlidingTap
	{
	public:
		using ClassSums = double[REFLECTION_CLASS_COUNT];

		void reset(const ImageTap &tap);
		void accumulate(const DelayBuffer &delay, const ImageTap &tap, ClassSums &left, ClassSums &right);

	private:
		GlidingLength length;
		GlidingValue gainLeft, gainRight, airPole;
		OnePoleLowpass air;
	};
}
