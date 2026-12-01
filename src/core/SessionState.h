// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <juce_core/juce_core.h>

namespace instrument
{
	// Layout of the plugin state saved in a host session:
	//   <GRM_MONOLITH_STATE version="2"> <PARAMS .../> <SEQUENCER .../> <MIDI_LEARN .../> </GRM_MONOLITH_STATE>
	// Each part is stored once, side by side, so a reload never picks up a stale copy.
	// Version 1 sessions (parameters at the root, other parts appended as children, possibly several times)
	// are still read: the last copy of each part is the most recent one.
	class SessionState
	{
	public:
		struct Parts
		{
			std::unique_ptr<juce::XmlElement> parameters;
			std::unique_ptr<juce::XmlElement> sequencer;
			std::unique_ptr<juce::XmlElement> midiLearn;
		};

		static std::unique_ptr<juce::XmlElement> compose(const juce::XmlElement &parameters, const juce::XmlElement &sequencer, const juce::XmlElement &midiLearn);

		// `parametersTag` is the root tag of the parameter tree. Missing parts are left null.
		static Parts decompose(const juce::XmlElement &root, const juce::String &parametersTag);
	};
}
