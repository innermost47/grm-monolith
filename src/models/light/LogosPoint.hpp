// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument::light
{
	// One place of the line round the flower.
	struct LogosPoint
	{
		float reach = 0.0f;				 // from the centre: 1 where the flower may go no further
		float half = 0.0f;				 // of its width: 0 a thread, 1 the broadest stroke
		float ink = 0.0f;				 // 0 the gold it is made of, 1 the colour of whoever struck there
		float red = 0.0f, green = 0.0f, blue = 0.0f; // that colour, 0 to 1
	};
}
