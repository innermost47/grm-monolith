// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// Whose vocal tract it is. The order is saved in sessions: append only.
	enum Singer : int
	{
		SingerMan = 0,
		SingerWoman,
		SingerChild,
		SINGER_COUNT
	};
}
