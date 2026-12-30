// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/room/RoomConfig.hpp"

namespace grmtest
{
	// Whether two room designs are the same, value for value: every delay, loss, path and image.
	class RoomComparison
	{
	public:
		static bool same(const instrument::RoomConfig &a, const instrument::RoomConfig &b);

	private:
		static bool sameLoss(const instrument::LineLoss &a, const instrument::LineLoss &b);
		static bool sameTap(const instrument::ImageTap &a, const instrument::ImageTap &b);
	};
}
