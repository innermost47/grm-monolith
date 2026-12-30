// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "models/strings/StringPose.hpp"

namespace ui
{
	// The strings of an instrument as they are drawn: those its notes are played on, bass first, the open ones of its rhythm,
	// and the sympathetic ones under them. A string that is not there keeps its place in the list.
	struct StringsPose
	{
		std::vector<StringPose> played, drones, sympathetic;
		bool ownMetal = true; // each shines like its own metal; otherwise like the material of the module
	};
}
