// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <juce_core/juce_core.h>

namespace instrument
{
	// Where the plugin keeps what belongs to the person who plays: sounds and settings on one side, projects on the other.
	class AppFolders
	{
	public:
		static juce::File data();
		static juce::File documents(); // the former one as long as it is there: projects are not doubled

		// Once, before anything is read: what was kept under the former name is copied under the new one, without replacing
		// anything. The former folder stays as it is, for the releases that still read it.
		static void bringOver();
		static void bringFolder(const juce::File &former, const juce::File &now);
		static void bringFile(const juce::File &former, const juce::File &now);
	};
}
