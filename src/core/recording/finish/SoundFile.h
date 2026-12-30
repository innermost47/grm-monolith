// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include "models/recording/ExportFormat.hpp"

namespace instrument
{
	// A file that a finished take is written to, whatever its format.
	class SoundFile
	{
	public:
		virtual ~SoundFile() = default;
		virtual bool write(const juce::AudioBuffer<float> &sound, int frames) = 0; // false when the disk takes no more
		virtual bool finish() = 0;												   // it is whole and closed, or false

		struct Look
		{
			ExportFormat format;
			double rate = 48000.0;
			juce::String title;
			bool exact = false; // its samples already have that many bits: nothing to round
		};
		static std::unique_ptr<SoundFile> create(const juce::File &target, const Look &look); // none when it cannot be written
		static double bytesPerSecond(const ExportFormat &format, double rate);				  // at the most
		static constexpr double LONGEST_AIFF = 4.0e9;										  // bytes: its lengths are written on 32 bits
	};
}
