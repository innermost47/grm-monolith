// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <juce_core/juce_core.h>

namespace instrument
{
	// A project saved while one button made every track listen: each module gets that switch for itself, in all of its sounds. Pages with
	// nothing written stay silent, as nobody chose the contrary.
	class FeelMigration
	{
	public:
		static void bringOver(juce::XmlElement &parameters, juce::XmlElement *sequencer);

	private:
		static void open(juce::XmlElement &sound);
		static void openAll(juce::XmlElement &parent); // the sounds of the scenes, however deep
	};
}
