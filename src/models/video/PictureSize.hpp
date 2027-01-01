// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	struct PictureSize
	{
		int width = 0, height = 0; // pixels
		bool empty() const { return width <= 0 || height <= 0; }
		bool operator==(const PictureSize &o) const { return width == o.width && height == o.height; }
		bool operator!=(const PictureSize &o) const { return !(*this == o); }
	};
}
