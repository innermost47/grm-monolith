// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <juce_core/juce_core.h>

namespace instrument
{
	// How takes are called, by names that every system accepts. No take ever replaces another file.
	class TakeNames
	{
	public:
		static juce::String legal(const juce::String &wanted); // empty when nothing of it can be kept
		// <folder>/<project>/<project> 2026-12-30 14-05-12.wav, with a number when it is already there.
		static juce::File fresh(const juce::File &folder, const juce::String &project, juce::Time now, const juce::String &extension);
		// How a take is told in a list: when it was played as long as it bears the name it was born with, its name otherwise.
		static juce::String told(const juce::File &take, const juce::String &project, juce::Time now);
		// Empty once it is done, what to say otherwise.
		static juce::String rename(const juce::File &take, const juce::String &wanted, juce::File &renamed);

	private:
		static constexpr const char *STAMP = "%Y-%m-%d %H-%M-%S";
	};
}
