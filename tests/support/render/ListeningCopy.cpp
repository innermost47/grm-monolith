// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/render/ListeningCopy.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <juce_audio_formats/juce_audio_formats.h>
#include "support/reference/PianoReference.hpp"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	using namespace grmtest::piano;

	juce::File ListeningCopy::file(const std::string &path)
	{
		const auto utf8 = std::filesystem::path(path).u8string();
		return juce::File::getCurrentWorkingDirectory().getChildFile(juce::String::fromUTF8(utf8.c_str()));
	}

	bool ListeningCopy::write(const std::vector<float> &samples, const juce::File &file)
	{
		if (file.exists() || !file.hasFileExtension("wav"))
		{
			std::fprintf(stderr, "Choose a new .wav file for each listening copy.\n");
			return false;
		}
		float peak = 0.0f;
		for (float sample : samples)
			peak = std::max(peak, std::abs(sample));
		if (!(peak > 0.0f))
			return false;
		const float gain = juce::Decibels::decibelsToGain(LISTENING_PEAK_DBFS) / peak;
		juce::TemporaryFile temp(file);
		auto stream = temp.getFile().createOutputStream();
		if (!stream || !stream->openedOk())
			return false;
		juce::WavAudioFormat format;
		std::unique_ptr<juce::AudioFormatWriter> writer(format.createWriterFor(
			stream.get(), DEFAULT_SAMPLE_RATE, RENDER_CHANNELS, LISTENING_BITS, {}, 0));
		if (!writer)
			return false;
		stream.release(); // The writer owns the stream on success.
		juce::AudioBuffer<float> block(RENDER_CHANNELS, RENDER_BLOCK_SIZE);
		const size_t frames = samples.size() / RENDER_CHANNELS;
		for (size_t start = 0; start < frames; start += RENDER_BLOCK_SIZE)
		{
			const int count = static_cast<int>(std::min<size_t>(RENDER_BLOCK_SIZE, frames - start));
			for (int channel = 0; channel < RENDER_CHANNELS; ++channel)
				for (int i = 0; i < count; ++i)
					block.setSample(channel, i, gain * samples[(start + i) * RENDER_CHANNELS + channel]);
			if (!writer->writeFromAudioSampleBuffer(block, 0, count))
				return false;
		}
		writer.reset();
		auto input = temp.getFile().createInputStream();
		if (!input)
			return false;
		std::unique_ptr<juce::AudioFormatReader> reader(format.createReaderFor(input.release(), true));
		if (!reader || reader->lengthInSamples != static_cast<juce::int64>(frames) || reader->sampleRate != DEFAULT_SAMPLE_RATE ||
			reader->numChannels != RENDER_CHANNELS || reader->bitsPerSample != LISTENING_BITS)
			return false;
		reader.reset();
		if (!temp.overwriteTargetFileWithTemporary())
			return false;
		std::printf("Listening copy: %zu frames, gain %+.3f dB\n", frames, juce::Decibels::gainToDecibels(gain));
		return true;
	}
}
