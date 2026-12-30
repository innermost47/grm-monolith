// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <atomic>

namespace instrument
{
	// Which part of the room is drawn: how much larger than when it is seen whole, and what stands in the middle, from the
	// listener, on the stretched scale of the drawing.
	struct RoomFraming
	{
		static constexpr float MOST = 12.0f;
		std::atomic<float> zoom{1.0f}, x{0.0f}, y{0.0f};
	};
}
