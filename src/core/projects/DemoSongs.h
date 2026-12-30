// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include <juce_core/juce_core.h>
#include "models/projects/DemoSong.hpp"

namespace instrument
{
	// The songs in assets/demos, embedded. Each one can be taken again as it was at any time.
	class DemoSongs
	{
	public:
		static const std::vector<DemoSong> &all();
		static std::unique_ptr<juce::XmlElement> read(const DemoSong &song);
	};
}
