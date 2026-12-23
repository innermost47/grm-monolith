// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <mutex>
#include <string>
#include <vector>
#include <juce_core/juce_core.h>

namespace instrument
{
	// Where a double-click brings each knob back: its value in the sound that was loaded last, a preset, the sound of one
	// module or an instrument picked in a menu. They belong to the sound: a pattern and the session keep them with its
	// parameters. Any thread but the audio's.
	class KnobRests
	{
	public:
		using Values = std::vector<float>; // indexed like ParameterRegistry::definitions()

		KnobRests();
		Values all() const;
		void set(const Values &values);
		void put(const std::string &id, float value);
		float of(const std::string &id) const;

		// Beside the parameters of a saved sound: only where a knob has left its place.
		static void write(juce::XmlElement &sound, const Values &values);
		static bool isIn(const juce::XmlElement &sound); // an older sound says nothing of them
		static Values take(juce::XmlElement &sound);	 // only its parameters are left
		static Values of(const juce::XmlElement &sound); // of a sound just loaded: its own values

	private:
		mutable std::mutex lock;
		Values values;
	};
}
