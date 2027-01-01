// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/projects/Preferences.h"
#include "core/projects/PresetLibrary.h"

namespace instrument
{
	namespace
	{
		constexpr const char *FILE_NAME = "Preferences.settings", *ASK_DETAILS = "askBeforeDeletingDetails", *VISITED = "visited", *MAPPING = "firstMapping", *TIPS = "showTooltips";

		// Beside the presets. Other folders than the usual one, those of the tests, keep theirs to themselves.
		juce::File place(const juce::File &presets)
		{
			return (presets == PresetLibrary::defaultFolder() ? presets.getParentDirectory() : presets).getChildFile(FILE_NAME);
		}
	}

	Preferences::Preferences(const juce::File &presetFolder) : file(place(presetFolder)) {}

	juce::PropertiesFile Preferences::open() const { return juce::PropertiesFile(file, juce::PropertiesFile::Options()); }

	bool Preferences::asksForDetails() const { return open().getBoolValue(ASK_DETAILS, true); }

	void Preferences::askForDetails(bool ask) { keep(ASK_DETAILS, ask); }

	bool Preferences::showsTips() const { return open().getBoolValue(TIPS, true); }

	void Preferences::showTips(bool show) { keep(TIPS, show); }

	bool Preferences::hasVisited() const { return open().getBoolValue(VISITED, false); }

	void Preferences::setVisited() { keep(VISITED, true); }

	juce::String Preferences::firstMapping() const { return open().getValue(MAPPING); }

	void Preferences::setFirstMapping(const juce::String &name) { keep(MAPPING, name); }

	void Preferences::keep(const char *key, const juce::var &value)
	{
		auto kept = open();
		kept.setValue(key, value);
		kept.saveIfNeeded();
	}
}
