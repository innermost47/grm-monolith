// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/recording/TakeWriter.h"
#include "core/recording/RecordingConstants.hpp"

namespace instrument
{
	namespace
	{
		std::unique_ptr<juce::AudioFormat> formatOf(TakeFormat format)
		{
			if (format == TakeFormat::Flac24)
				return std::make_unique<juce::FlacAudioFormat>();
			return std::make_unique<juce::WavAudioFormat>(); // beyond 4 GB it goes on as RF64
		}
	}

	TakeWriter::TakeWriter(MasterFeed &from, const juce::File &file, TakeFormat format, double sampleRate, std::function<void()> whenEnded)
		: juce::Thread("Take writer"), feed(from), target(file), rate(sampleRate), ended(std::move(whenEnded)), block(recording::CHANNELS, recording::BLOCK), shape(sampleRate)
	{
		auto out = std::make_unique<juce::FileOutputStream>(target);
		if (!out->openedOk())
			return;
		stream = out.get();
		std::unique_ptr<juce::OutputStream> given = std::move(out);
		const auto &look = lookOf(format);
		const auto options = juce::AudioFormatWriterOptions{}
								 .withSampleRate(sampleRate)
								 .withNumChannels(recording::CHANNELS)
								 .withBitsPerSample(look.bits)
								 .withSampleFormat(look.floating ? juce::AudioFormatWriterOptions::SampleFormat::floatingPoint : juce::AudioFormatWriterOptions::SampleFormat::integral);
		writer = formatOf(format)->createWriterFor(given, options);
		if ((open = writer != nullptr))
			startThread(juce::Thread::Priority::high);
	}

	TakeWriter::~TakeWriter()
	{
		signalThreadShouldExit();
		notify();
		stopThread(-1); // it leaves when everything is written: a take is never cut short to gain time
		writer.reset();
	}

	void TakeWriter::run()
	{
		while (!threadShouldExit())
			if (!writeSome())
				wait(recording::EVERY_MS);
		while (writeSome())
			;
	}

	bool TakeWriter::writeSome()
	{
		const int some = feed.pull(block);
		if (some == 0)
			return false;
		if (end() != TakeEnd::None)
			return true; // the file is whole and stays so
		shape.add(block, some);
		if (!writer->writeFromAudioSampleBuffer(block, 0, some))
			give(target.getParentDirectory().isDirectory() ? TakeEnd::DiskFull : TakeEnd::DiskGone);
		else
		{
			frames.fetch_add(some);
			if ((unsaved += some) >= juce::roundToInt(recording::SAVED_EVERY * rate))
				save();
		}
		return true;
	}

	void TakeWriter::save()
	{
		unsaved = 0;
		writer->flush();
		stream->flush();
		if (!target.existsAsFile())
			give(TakeEnd::DiskGone);
		else if (target.getBytesFreeOnVolume() < keptFree.load())
			give(TakeEnd::DiskFull);
	}

	void TakeWriter::give(TakeEnd reason)
	{
		why.store(reason);
		if (ended)
			ended();
	}
}
