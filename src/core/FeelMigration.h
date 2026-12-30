// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <juce_core/juce_core.h>

namespace instrument
{
	// A project saved while one button made every track listen: each module gets that switch for itself, in all of its sounds. Pages with
	// nothing written stay silent, as nobody chose the contrary. One saved while tracks rode the wave of the dice: they follow the
	// musician instead.
	class FeelMigration
	{
	public:
		static void bringOver(juce::XmlElement &parameters, juce::XmlElement *sequencer);

	private:
		static unsigned riding(const juce::XmlElement &sequencer); // the modules on the wave, one bit each
		static void open(juce::XmlElement &sound, unsigned modules);
		static void openAll(juce::XmlElement &parent, unsigned modules); // the sounds of the scenes, however deep
	};
}
