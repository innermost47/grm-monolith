// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/recording/finish/SoundFile.h"
#include "core/recording/RecordingConstants.hpp"
#include "core/recording/finish/Mp3File.h"
#include "core/recording/finish/PcmFile.h"

namespace instrument
{
	std::unique_ptr<SoundFile> SoundFile::create(const juce::File &target, const Look &look)
	{
		if (look.format.kind == ExportKind::Mp3)
		{
			auto file = std::make_unique<Mp3File>(target, look);
			return file->isOpen() ? std::move(file) : nullptr;
		}
		auto file = std::make_unique<PcmFile>(target, look);
		return file->isOpen() ? std::move(file) : nullptr;
	}

	double SoundFile::bytesPerSecond(const ExportFormat &format, double rate)
	{
		const auto &its = format.its();
		return its.rate > 0 ? 1.1 * 1000.0 * its.rate / 8.0 : rate * recording::CHANNELS * its.bits / 8.0;
	}
}
