// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/DelayBuffer.h"
#include "core/GlidingLength.h"
#include "core/GlidingValue.h"
#include "core/OnePoleLowpass.h"
#include "models/ImageTap.hpp"
#include "models/ReflectionClass.hpp"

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
