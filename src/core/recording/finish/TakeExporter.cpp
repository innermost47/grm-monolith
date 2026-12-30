// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/recording/finish/TakeExporter.h"
#include "core/recording/RecordingConstants.hpp"
#include "core/recording/TakeLibrary.h"
#include "core/recording/TakeWriter.h"
#include "core/recording/finish/FinishedTake.h"
#include "core/recording/finish/SoundFile.h"
#include "core/recording/finish/TakeLeveller.h"

namespace instrument
{
	namespace
	{
		constexpr const char *FULL = "The disk is full: the export was not made.";
	}

	juce::File TakeExporter::usualFolder() { return juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("GRMi Monolith/Exports"); }

	ExportFormat TakeExporter::format() const
	{
		ExportFormat kept;
		kept.kind = static_cast<ExportKind>(juce::jlimit(0, static_cast<int>(ExportKind::Count) - 1, settings.getIntValue(KIND_KEY)));
		kept.quality = qualityOf(kept.kind);
		kept.rate = juce::jmax(0.0, settings.getDoubleValue(RATE_KEY));
		if (kept.rate > 0.0 && !ExportFormat::holds(kept.kind, kept.rate))
			kept.rate = 0.0;
		return kept;
	}

	int TakeExporter::qualityOf(ExportKind kind) const
	{
		const auto &look = lookOf(kind);
		return juce::jlimit(0, static_cast<int>(look.qualities.size()) - 1, settings.getIntValue(QUALITY_KEY + juce::String(static_cast<int>(kind)), look.usual));
	}

	void TakeExporter::choose(const ExportFormat &format)
	{
		settings.setValue(KIND_KEY, static_cast<int>(format.kind));
		settings.setValue(QUALITY_KEY + juce::String(static_cast<int>(format.kind)), format.quality); // each format keeps its own
		settings.setValue(RATE_KEY, format.rate);
	}

	juce::File TakeExporter::suggestion(const juce::File &take) const
	{
		const juce::File kept(settings.getValue(FOLDER_KEY));
		return (kept.isDirectory() ? kept : usualFolder()).getChildFile(take.getFileNameWithoutExtension() + lookOf(format().kind).extension);
	}

	juce::String TakeExporter::problem() const
	{
		const std::lock_guard lock(guard);
		return trouble;
	}

	void TakeExporter::say(const juce::String &problem)
	{
		const std::lock_guard lock(guard);
		trouble = problem;
	}

	bool TakeExporter::start(const TakeRecipe &recipe, const juce::File &target)
	{
		if (isBusy())
			return false;
		stopThread(-1);
		made.store(false);
		job = recipe;
		into = format();
		place = target;
		if (target == recipe.take)
		{
			say("An export never takes the place of its take: give it another name.");
			return false;
		}
		if (!target.getParentDirectory().createDirectory())
		{
			say("Nothing can be written in " + target.getParentDirectory().getFullPathName());
			return false;
		}
		settings.setValue(FOLDER_KEY, target.getParentDirectory().getFullPathName());
		say({});
		part.store(0.0);
		busy.store(true);
		startThread(juce::Thread::Priority::low); // whoever plays comes first
		return true;
	}

	void TakeExporter::run()
	{
		const auto said = make();
		say(said);
		made.store(said.isEmpty() && !threadShouldExit());
		busy.store(false);
	}

	juce::String TakeExporter::make()
	{
		const auto unreadable = "\"" + job.take.getFileNameWithoutExtension() + "\" cannot be read.";
		double begins = 0.0;
		if (!job.polish.isNone() && !job.levels.known)
		{
			job.levels = TakeLeveller::find(job, [this] { return !threadShouldExit(); });
			begins = MEASURED;
			if (threadShouldExit())
				return {};
			if (!job.levels.known)
				return unreadable;
		}
		auto file = TakeLibrary::reader(job.take);
		if (file == nullptr || file->sampleRate <= 0.0)
			return unreadable;
		const double rate = into.rateFor(file->sampleRate);
		const auto &its = into.its();
		const bool same = rate == file->sampleRate && job.polish.isNone();
		auto finish = FinishSettings::of(job.polish, job.levels);
		if (job.polish.isNone() && its.floating)
			finish.ceiling = FinishSettings::OPEN; // a file that can hold more than the full scale keeps it
		const bool exact = same && !file->usesFloatingPointData && static_cast<int>(file->bitsPerSample) <= its.bits && job.program->parts.size() == 1 && job.program->fades == TakeFades{} && job.program->length() == file->lengthInSamples;
		FinishedTake sound(std::move(file), job.program, rate, finish);

		const double bytes = SoundFile::bytesPerSecond(into, rate) * static_cast<double>(sound.length()) / rate;
		if (into.kind == ExportKind::Aiff && bytes > SoundFile::LONGEST_AIFF)
			return "AIFF cannot hold a take that long: WAV and FLAC can.";
		const auto folder = place.getParentDirectory();
		const auto isFull = [&](double more) { return static_cast<double>(folder.getBytesFreeOnVolume()) < more + static_cast<double>(TakeWriter::keptFree.load()); };
		if (isFull(into.kind == ExportKind::Flac ? 0.0 : bytes)) // nobody knows how long a FLAC will be
			return FULL;

		const juce::TemporaryFile draft(place, juce::TemporaryFile::useHiddenFile);
		{
			const auto written = SoundFile::create(draft.getFile(), {into, rate, place.getFileNameWithoutExtension(), exact});
			if (written == nullptr)
				return "Nothing can be written in " + folder.getFullPathName();
			juce::AudioBuffer<float> block(recording::CHANNELS, recording::BLOCK);
			std::int64_t done = 0, looked = 0;
			for (int some = recording::BLOCK; some == recording::BLOCK;)
			{
				if (threadShouldExit())
					return {};
				some = sound.read(block, recording::BLOCK);
				if (some > 0 && !written->write(block, some))
					return folder.isDirectory() ? juce::String(FULL) : "The folder is not there any more: " + folder.getFullPathName();
				done += some;
				if (static_cast<double>(done - looked) > rate * recording::SAVED_EVERY * 10.0)
				{
					looked = done;
					if (isFull(0.0))
						return FULL;
				}
				part.store(begins + (1.0 - begins) * static_cast<double>(done) / static_cast<double>(juce::jmax<std::int64_t>(1, sound.length())));
			}
			if (!written->finish())
				return FULL;
		}
		if (!job.take.existsAsFile()) // its disk is gone: silence was read
			return unreadable;
		if (!draft.overwriteTargetFileWithTemporary())
			return "\"" + place.getFileName() + "\" is used by another application: give the export another name.";
		return {};
	}
}
