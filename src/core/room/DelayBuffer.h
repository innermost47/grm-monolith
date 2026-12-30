// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>

namespace instrument
{
	// A circular delay memory, read at any fractional length (linear interpolation) and as many times per sample as
	// needed: every delay of the room is one, or several taps on one.
	class DelayBuffer
	{
	public:
		// Allocates (never on the audio thread) at least `capacity` samples plus a margin for interpolation.
		void prepare(int capacity);
		void clear();
		// The longest length read() accepts.
		double longest() const { return static_cast<double>(buffer.size()) - 2.0; }
		// The sample written `length` samples ago (1 = the last one written). Read before write() in a sample.
		double read(double length) const;
		void write(double x);

	private:
		std::vector<double> buffer;
		int pos = 0;
	};
}
