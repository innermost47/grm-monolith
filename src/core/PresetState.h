// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <juce_core/juce_core.h>

namespace instrument
{
	// A preset is a sound: the parameters of the session (ParamDef::session, such as the MIDI mode) are neither
	// saved in it nor changed by loading it. Works on the parameter tree's XML (<PARAM id value/>).
	class PresetState
	{
	public:
		// The parameters as a preset saves them: `parameters` without the session's.
		static std::unique_ptr<juce::XmlElement> sound(const juce::XmlElement &parameters);
		// Older sounds must not inherit active slots from the previously loaded sound.
		static void fillMissingSoundParameters(juce::XmlElement &parameters);
		// Gives a preset's state the session's values of `current`, so that loading it leaves them as they are.
		static void keepSession(juce::XmlElement &preset, const juce::XmlElement &current);
	};
}
