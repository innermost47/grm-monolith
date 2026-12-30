// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <random>
#include <vector>
#include "core/recording/finish/SoundFile.h"

namespace instrument
{
	// WAV, AIFF, FLAC and Ogg Vorbis, by the writers of JUCE. The samples are rounded here: on 16 bits with the noise of two dice, that
	// makes of what is lost an even breath instead of a distortion that follows the music (TPDF dither).
	class PcmFile final : public SoundFile
	{
	public:
		PcmFile(const juce::File &target, const Look &look);
		bool isOpen() const { return writer != nullptr; }
		bool write(const juce::AudioBuffer<float> &sound, int frames) override;
		bool finish() override;

	private:
		int rounded(double sample);

		const juce::File target;
		const int bits;
		const bool floating, noise;
		std::unique_ptr<juce::AudioFormatWriter> writer;
		juce::FileOutputStream *stream = nullptr; // the writer owns it
		std::array<std::vector<int>, 2> whole;
		std::minstd_rand dice;
		std::int64_t written = 0;
	};
}
