// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include <vector>
#include <juce_core/juce_core.h>

namespace grmtest
{
	// A 24-bit WAV for Anthony to listen to, normalised to a fixed peak after every measurement.
	class ListeningCopy
	{
	public:
		// A path given on the command line, relative to the working directory, in UTF-8.
		static juce::File file(const std::string &path);
		// Interleaved stereo samples. Refuses to overwrite: each listening copy gets a new file.
		static bool write(const std::vector<float> &samples, const juce::File &file);
	};
}
