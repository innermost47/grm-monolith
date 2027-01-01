// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <juce_data_structures/juce_data_structures.h>

namespace instrument
{
	// What a person chose once for all their projects, the same in the application and in every host. Message thread only.
	class Preferences
	{
	public:
		explicit Preferences(const juce::File &presetFolder);

		bool asksForDetails() const; // before a note, a step or a point is deleted
		void askForDetails(bool ask);
		bool showsTips() const; // the words that come beside what the mouse is on
		void showTips(bool show);
		bool hasVisited() const; // been shown round, once
		void setVisited();
		juce::String firstMapping() const; // the one new projects start with, empty for none (MappingLibrary)
		void setFirstMapping(const juce::String &name);

	private:
		void keep(const char *key, const juce::var &value);
		juce::PropertiesFile open() const; // each time: other instances write it too
		const juce::File file;
	};
}
