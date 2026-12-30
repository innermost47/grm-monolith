// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <juce_core/juce_core.h>
#include "models/projects/SessionParts.hpp"

namespace instrument
{
	// Layout of the plugin state saved in a host session:
	//   <GRM_MONOLITH_STATE version="2" preset="..."> <PARAMS .../> <SEQUENCER .../> <MIDI_LEARN .../> <VIEW .../> </GRM_MONOLITH_STATE>
	// Each part is stored once, side by side, so a reload never picks up a stale copy.
	// Version 1 sessions (parameters at the root, other parts appended as children, possibly several times)
	// are still read: the last copy of each part is the most recent one.
	class SessionState
	{
	public:
		using Parts = SessionParts;

		static std::unique_ptr<juce::XmlElement> compose(const juce::XmlElement &parameters, const juce::XmlElement &sequencer,
													  const juce::XmlElement &midiLearn, const juce::XmlElement &view, const juce::String &preset, bool dirty,
													  const juce::XmlElement *midiRoutes = nullptr);

		// `parametersTag` is the root tag of the parameter tree. Missing parts are left null.
		static Parts decompose(const juce::XmlElement &root, const juce::String &parametersTag);

		static void forgetView(juce::XmlElement &root); // what is left is what is heard
	};
}
