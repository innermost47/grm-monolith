// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/recording/MasterRecorder.h"
#include "core/projects/Identity.hpp"
#include "core/recording/RecordingConstants.hpp"
#include "core/recording/TakeLibrary.h"
#include "core/recording/TakeNames.h"
#include "core/recording/TakeStore.h"

namespace instrument
{
	MasterRecorder::~MasterRecorder()
	{
		close();
		cancelPendingUpdate();
	}

	void MasterRecorder::prepare(double sampleRate)
	{
		rate = sampleRate;
		if (!isRecording() || running == rate)
			return;
		const auto project = played;
		stop();
		start(project);
	}

	juce::File MasterRecorder::fresh(const juce::String &project, const juce::String &extension, juce::String &why) const
	{
		const auto refused = [&why](const juce::String &text)
		{
			why = text;
			return juce::File();
		};
		if (rate <= 0.0)
			return refused("No audio output is running: choose one in Home, Audio.");
		const auto to = folder();
		if (!to.isDirectory() && (!usualFolder() || to.createDirectory().failed()))
			return refused("The folder of the recordings is not there: " + to.getFullPathName());
		if (to.getBytesFreeOnVolume() < TakeWriter::keptFree.load())
			return refused("The disk is full. Nothing was recorded.");
		// Two applications may start in the same second: one name each.
		juce::InterProcessLock names(juce::String(identity::NAME) + " takes");
		const juce::InterProcessLock::ScopedLockType alone(names);
		const auto file = TakeNames::fresh(to, project, juce::Time::getCurrentTime(), extension);
		if (file.create().failed())
			return refused("Nothing can be written in " + file.getParentDirectory().getFullPathName());
		return file;
	}

	bool MasterRecorder::start(const juce::String &project)
	{
		if (isRecording())
			return true;
		trouble = {};
		const auto file = fresh(project, lookOf(format()).extension, trouble);
		if (file == juce::File())
			return false;
		writer = std::make_unique<TakeWriter>(entry, file, format(), rate, [this] { triggerAsyncUpdate(); });
		if (!writer->isOpen())
		{
			writer.reset();
			file.deleteFile();
			trouble = "Nothing can be written in " + file.getParentDirectory().getFullPathName();
			return false;
		}
		played = project;
		running = rate;
		entry.open(rate);
		return true;
	}

	void MasterRecorder::stop()
	{
		if (!isRecording())
			return;
		const auto why = writer->end();
		const double missing = static_cast<double>(entry.lost()) / running;
		close();
		if (why == TakeEnd::DiskFull)
			trouble = "The disk is full: the take stopped there. What was played before is saved.";
		else if (why == TakeEnd::DiskGone)
			trouble = "The disk of the recordings is gone: the take stopped there.";
		else if (missing > 0.0)
			trouble = "The disk was too slow: " + juce::String(missing, 1) + " s of this take are missing.";
	}

	void MasterRecorder::close()
	{
		if (!isRecording())
			return;
		entry.close();
		const auto take = writer->file();
		writer.reset();
		if (const auto tempo = entry.tempo(); tempo.known())
			if (const auto read = TakeLibrary::reader(take); read != nullptr)
				TakeStore::write(take, read->lengthInSamples, {tempo, {}});
		++ended;
	}

	void MasterRecorder::handleAsyncUpdate()
	{
		if (isRecording() && writer->end() != TakeEnd::None)
			stop();
	}

	TakeFormat MasterRecorder::format() const
	{
		return static_cast<TakeFormat>(juce::jlimit(0, static_cast<int>(TakeFormat::Count) - 1, settings.getIntValue(FORMAT_KEY)));
	}
	void MasterRecorder::choose(TakeFormat format) { settings.setValue(FORMAT_KEY, static_cast<int>(format)); }

	TakeOrder MasterRecorder::order() const
	{
		return static_cast<TakeOrder>(juce::jlimit(0, static_cast<int>(TakeOrder::Count) - 1, settings.getIntValue(ORDER_KEY)));
	}
	void MasterRecorder::choose(TakeOrder order) { settings.setValue(ORDER_KEY, static_cast<int>(order)); }

	juce::File MasterRecorder::folder() const
	{
		const auto path = settings.getValue(FOLDER_KEY);
		return juce::File::isAbsolutePath(path) ? juce::File(path) : defaultFolder();
	}
	void MasterRecorder::choose(const juce::File &folder) { settings.setValue(FOLDER_KEY, folder == juce::File() || folder == defaultFolder() ? juce::String() : folder.getFullPathName()); }

	juce::File MasterRecorder::defaultFolder()
	{
		return juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile(identity::NAME).getChildFile("Recordings");
	}

	double MasterRecorder::secondsFree(std::int64_t bytes) const
	{
		const double each = (rate > 0.0 ? rate : 48000.0) * recording::CHANNELS * lookOf(format()).bits / 8;
		return static_cast<double>(juce::jmax<std::int64_t>(0, bytes - recording::KEPT_FREE)) / each;
	}
}
