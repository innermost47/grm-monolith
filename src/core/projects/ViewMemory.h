// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <juce_core/juce_core.h>
#include "models/window/ViewState.hpp"

namespace instrument
{
	// The window's state as a part of the session (SessionState).
	class ViewMemory
	{
	public:
		static std::unique_ptr<juce::XmlElement> toXml(const ViewState &state);
		// Anything missing or out of range keeps its default.
		static void fromXml(const juce::XmlElement &xml, ViewState &state);
	};
}
