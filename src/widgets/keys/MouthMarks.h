// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/engine/CoreConstants.hpp"
#include "widgets/keys/KeyMarks.h"
#include "widgets/knobs/ParamWatch.h"
#include "widgets/shell/UiContext.h"

// The keys that are a mouth, on the piano: whose they are, what each one is, and those that make what is said now, whoever says it.
class MouthMarks
{
public:
	static constexpr int NOBODY = -1;
	explicit MouthMarks(UiContext &context);

	bool moved(); // since the last look
	int moduleOf(int key) const { return owner[static_cast<std::size_t>(key)]; } // of a place, a way or a vowel
	bool takes(int module, int key) const; // it is no note for that one
	bool sounds(int key) const { return lit[static_cast<std::size_t>(key)]; }
	void paint(juce::Graphics &g, int key, juce::Rectangle<float> area, const KeyMarks &marks) const; // its name, and the stripe of the mouth or of the vowels
	juce::String nameOf(int key) const; // what it is to a mouth, empty for a note

private:
	void read();
	UiContext &ui;
	ParamWatch watch;
	std::array<bool, instrument::NUM_MODULES> speaks{};
	std::array<int, instrument::MIDI_KEY_COUNT> owner{};
	std::array<bool, instrument::MIDI_KEY_COUNT> lit{};
	std::array<int, instrument::NUM_MODULES> said{};
};
