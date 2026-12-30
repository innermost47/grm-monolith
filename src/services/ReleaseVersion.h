// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <juce_core/juce_core.h>
#include <optional>
#include <string>
#include "models/projects/Release.hpp"

namespace instrument
{
	// Reading GitHub's answer and comparing versions, whatever their form ("v0.4.0", "0.4", "0.4.0-beta").
	class ReleaseVersion
	{
	public:
		// Is `candidate` later than `current`?
		static bool isNewer(const std::string &candidate, const std::string &current);
		// The latest release out of GitHub's answer (its tag_name), if it has one.
		static std::optional<Release> parse(const juce::String &json);
	};
}
