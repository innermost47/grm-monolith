// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>

namespace instrument
{
	// A published release of the plugin, as GitHub tells it: its version ("v0.3.0") and its download page.
	struct Release
	{
		std::string version;
		std::string url;
	};
}
