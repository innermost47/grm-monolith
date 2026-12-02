// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// Where the plugin looks for its own releases, and how it remembers a version the player chose to skip.
	inline constexpr const char *RELEASES_API = "https://api.github.com/repos/innermost47/grm-monolith/releases/latest";
	inline constexpr const char *RELEASES_PAGE = "https://github.com/innermost47/grm-monolith/releases/latest";
	inline constexpr const char *GRM_CORE_PAGE = "https://github.com/innermost47/grm-core";
	inline constexpr const char *HTTP_USER_AGENT = "GRM-Monolith";
	inline constexpr int UPDATE_TIMEOUT_MS = 5000;
	inline constexpr int UPDATE_STOP_GRACE_MS = 1000;
	inline constexpr const char *SETTINGS_NAME = "GRM Monolith";
	inline constexpr const char *SKIPPED_VERSION_KEY = "skipped_version";
}
