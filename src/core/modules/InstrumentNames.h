// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <atomic>
#include <mutex>
#include "models/window/GivenName.hpp"

namespace instrument
{
	// The names given to the instruments of the modules, and to the strokes of their drums. They belong to the sound: a preset, a scene and the session keep
	// them with its parameters. Any thread but the audio's.
	class InstrumentNames
	{
	public:
		GivenNames all() const;
		void set(const GivenNames &names);
		void give(int module, const GivenName &name, const juce::String &sound = {}); // an empty name restores the instrument label
		ModuleNames of(int module) const;
		juce::String given(int module, const juce::String &instrument) const; // to this instrument; empty: none
		void givePad(int module, int pad, const GivenName &name);				 // the same for the stroke of a pad
		juce::String givenPad(int module, int pad, const juce::String &stroke) const;
		int version() const { return changes.load(); }						// grows with each change

		// Beside the parameters of a saved sound.
		static void write(juce::XmlElement &sound, const GivenNames &names);
		static GivenNames take(juce::XmlElement &sound); // only its parameters are left

		static constexpr int LONGEST = 40, LONGEST_PAD = 24; // letters

	private:
		mutable std::mutex lock;
		GivenNames names;
		std::atomic<int> changes{0};
	};
}
