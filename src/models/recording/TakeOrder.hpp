// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// How the takes are listed. Kept in the settings by its number: new ones at the end.
	enum class TakeOrder { Newest, Oldest, Name, Longest, Count };
	inline constexpr const char *TAKE_ORDERS[static_cast<int>(TakeOrder::Count)] = {"Newest first", "Oldest first", "By name", "Longest first"};
}
