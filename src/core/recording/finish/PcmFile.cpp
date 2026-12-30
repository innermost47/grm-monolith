// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/recording/finish/PcmFile.h"
#include <cmath>
#include "core/recording/RecordingConstants.hpp"
#include "core/recording/TakeLibrary.h"

namespace instrument
{
	namespace
	{
		std::unique_ptr<juce::AudioFormat> formatOf(ExportKind kind)
		{
			switch (kind)
			{
			case ExportKind::Flac: return std::make_unique<juce::FlacAudioFormat>();
			case ExportKind::Aiff: return std::make_unique<juce::AiffAudioFormat>();
			case ExportKind::Ogg: return std::make_unique<juce::OggVorbisAudioFormat>();
			default: return std::make_unique<juce::WavAudioFormat>(); // beyond 4 GB it goes on as RF64
			}
		}
	}

	PcmFile::PcmFile(const juce::File &file, const Look &look)
		: target(file), bits(look.format.its().bits > 0 ? look.format.its().bits : 32), floating(look.format.its().floating), noise(bits == 16 && !look.exact)
	{
		auto out = std::make_unique<juce::FileOutputStream>(target);
		if (!out->openedOk())
			return;
		stream = out.get();
		std::unique_ptr<juce::OutputStream> given = std::move(out);
		const auto format = formatOf(look.format.kind);
		auto options = juce::AudioFormatWriterOptions{}
						   .withSampleRate(look.rate)
						   .withNumChannels(recording::CHANNELS)
						   .withBitsPerSample(bits)
						   .withSampleFormat(floating ? juce::AudioFormatWriterOptions::SampleFormat::floatingPoint : juce::AudioFormatWriterOptions::SampleFormat::integral);
		if (look.format.kind == ExportKind::Ogg)
		{
			const auto names = format->getQualityOptions();
			for (int i = 0; i < names.size(); ++i)
				if (names[i].getIntValue() == look.format.its().rate)
					options = options.withQualityOptionIndex(i);
			options = options.withMetadataValues({{juce::OggVorbisAudioFormat::id3title, look.title}});
		}
		else if (look.format.kind == ExportKind::Wav)
			options = options.withMetadataValues({{juce::WavAudioFormat::riffInfoTitle, look.title}});
		writer = format->createWriterFor(given, options);
	}

	int PcmFile::rounded(double sample)
	{
		const double steps = std::ldexp(1.0, bits - 1);
		double value = sample * steps;
		if (noise)
			value += static_cast<double>(dice() - 1.0 * dice()) / static_cast<double>(std::minstd_rand::max());
		return static_cast<int>(juce::jlimit(-steps, steps - 1.0, std::rint(value)) * std::ldexp(1.0, 32 - bits)); // the writers take the top of an int
	}

	bool PcmFile::write(const juce::AudioBuffer<float> &sound, int frames)
	{
		const int *channels[3]{};
		for (int c = 0; c < recording::CHANNELS; ++c)
		{
			auto &side = whole[static_cast<std::size_t>(c)];
			side.resize(static_cast<std::size_t>(frames));
			const float *from = sound.getReadPointer(c);
			for (int i = 0; i < frames && !floating; ++i)
				side[static_cast<std::size_t>(i)] = rounded(from[i]);
			channels[c] = floating ? reinterpret_cast<const int *>(from) : side.data();
		}
		written += frames;
		return writer->write(channels, frames) && stream->getStatus().wasOk();
	}

	// A disk that is full may only say so at the end: what was written is read back.
	bool PcmFile::finish()
	{
		stream->flush();
		const bool well = stream->getStatus().wasOk();
		writer.reset();
		const auto back = TakeLibrary::reader(target);
		return well && (written == 0 || (back != nullptr && back->lengthInSamples == written));
	}
}
