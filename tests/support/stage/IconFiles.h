// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>

namespace grmtest
{
	// The plugin's embedded icons, as the tests find them in assets/icons.
	class IconFiles
	{
	public:
		// The file exists and the plugin can draw it: an SVG on a 256-unit view box with a filled path.
		static bool isDrawable(const std::string &file);
	};
}
