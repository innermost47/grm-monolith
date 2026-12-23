// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <optional>
#include <juce_core/juce_core.h>

namespace instrument
{
	struct SessionParts
	{
		std::unique_ptr<juce::XmlElement> parameters;
		std::unique_ptr<juce::XmlElement> sequencer;
		std::unique_ptr<juce::XmlElement> midiLearn;
		std::unique_ptr<juce::XmlElement> view; // absent in older sessions
		std::unique_ptr<juce::XmlElement> midiRoutes; // the same
		std::optional<juce::String> preset; // Absent in older sessions, empty for an unnamed sound.
		bool presetDirty = false;
	};
}
