// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <optional>
#include <vector>
#include "core/projects/PresetLibrary.h"
#include "models/midi/PadLight.hpp"

namespace instrument
{
	// How controllers light their pads, by name: a few that are known, and the artist's own, one file each. Message thread only.
	class PadLampLibrary
	{
	public:
		explicit PadLampLibrary(juce::File folder, PresetLibrary::Removal removal = PresetLibrary::Removal::ToTrash);

		static const std::vector<PadLampProfile> &all(); // the first one suits most controllers
		static const PadLamp &usual(const juce::String &device); // before anybody has chosen

		static void write(juce::XmlElement &xml, const PadLamp &lamp);
		static PadLamp read(const juce::XmlElement &xml);

		const PresetLibrary &files() const { return library; }
		bool save(const juce::String &name, const PadLampProfile &lamp) const;
		std::optional<PadLampProfile> read(const juce::String &name) const;

		static constexpr const char *FOLDER = "Pad lights"; // in that of the presets

	private:
		PresetLibrary library;
	};
}
