// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/room/DelayBuffer.h"
#include <algorithm>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	void DelayBuffer::prepare(int capacity)
	{
		buffer.assign(static_cast<size_t>(std::max(capacity, 1) + ROOM_LINE_MARGIN), 0.0);
		clear();
	}

	void DelayBuffer::clear()
	{
		std::fill(buffer.begin(), buffer.end(), 0.0);
		pos = 0;
	}

	double DelayBuffer::read(double length) const
	{
		const int size = static_cast<int>(buffer.size());
		const int whole = static_cast<int>(length);
		const double frac = length - whole;
		int r1 = pos - whole;
		if (r1 < 0)
			r1 += size;
		const int r2 = r1 == 0 ? size - 1 : r1 - 1;
		return buffer[static_cast<size_t>(r1)] * (1.0 - frac) + buffer[static_cast<size_t>(r2)] * frac;
	}

	void DelayBuffer::write(double x)
	{
		buffer[static_cast<size_t>(pos)] = x;
		if (++pos == static_cast<int>(buffer.size()))
			pos = 0;
	}
}
