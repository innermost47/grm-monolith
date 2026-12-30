// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/recording/TakeLibrary.h"
#include <algorithm>
#include "core/recording/RecordingConstants.hpp"
#include "core/recording/TakeEdit.h"
#include "core/recording/TakeStore.h"

namespace instrument
{
	namespace
	{
		constexpr const char *PATTERN = "*.wav;*.flac;*.aif;*.aiff;*.mp3;*.ogg";
	}

	TakeLibrary::TakeLibrary() : juce::Thread("Take library") {}
	TakeLibrary::~TakeLibrary() { stopThread(-1); }

	const juce::AudioFormatManager &TakeLibrary::formats()
	{
		static const auto known = []
		{
			auto manager = std::make_unique<juce::AudioFormatManager>();
			manager->registerBasicFormats();
			return manager;
		}();
		return *known;
	}

	std::unique_ptr<juce::AudioFormatReader> TakeLibrary::reader(const juce::File &take)
	{
		return std::unique_ptr<juce::AudioFormatReader>(const_cast<juce::AudioFormatManager &>(formats()).createReaderFor(take)); // it changes nothing in there
	}

	void TakeLibrary::sort(std::vector<TakeEntry> &takes, TakeOrder order)
	{
		// Two that are equal stay in the order of their names, whatever the folder gives first; "take 2" comes before "take 10".
		const auto named = [](const TakeEntry &a, const TakeEntry &b)
		{
			const int by = a.file.getFileName().compareNatural(b.file.getFileName());
			return by != 0 ? by < 0 : a.file.getFullPathName() < b.file.getFullPathName();
		};
		std::sort(takes.begin(), takes.end(), [&](const TakeEntry &a, const TakeEntry &b)
		{
			if (order == TakeOrder::Longest && a.seconds != b.seconds)
				return a.seconds > b.seconds;
			if (order != TakeOrder::Name && a.written != b.written)
				return order == TakeOrder::Oldest ? a.written < b.written : a.written > b.written;
			return order == TakeOrder::Oldest || order == TakeOrder::Name ? named(a, b) : named(b, a);
		});
	}

	void TakeLibrary::look(const juce::File &folder, const juce::File &writing)
	{
		{
			const std::lock_guard lock(guard);
			if (folder != place)
				found.clear();
			place = folder;
			busy = writing;
		}
		watched.store(true);
		if (!isThreadRunning())
			startThread(juce::Thread::Priority::low);
		notify();
	}

	void TakeLibrary::rest() { watched.store(false); }

	std::vector<TakeEntry> TakeLibrary::takes() const
	{
		const std::lock_guard lock(guard);
		return found;
	}

	void TakeLibrary::run()
	{
		while (!threadShouldExit())
		{
			if (watched.load())
			{
				juce::File folder, writing;
				{
					const std::lock_guard lock(guard);
					folder = place;
					writing = busy;
				}
				read(folder, writing);
			}
			wait(recording::LOOK_MS);
		}
	}

	void TakeLibrary::read(const juce::File &folder, const juce::File &writing)
	{
		const auto before = takes();
		std::vector<TakeEntry> now;
		for (const auto &one : juce::RangedDirectoryIterator(folder, true, PATTERN, juce::File::findFiles))
		{
			if (threadShouldExit())
				return;
			TakeEntry entry{one.getFile(), one.getFile().getLastModificationTime()};
			if (entry.file == writing || entry.file.isHidden())
				continue;
			entry.noted = TakeStore::beside(entry.file).getLastModificationTime();
			const auto known = std::find_if(before.begin(), before.end(), [&](const TakeEntry &other) { return other.file == entry.file && other.written == entry.written && other.noted == entry.noted; });
			if (known != before.end())
				entry = *known;
			else if (const auto opened = reader(entry.file); opened != nullptr && opened->sampleRate > 0.0)
			{
				TakeEdit edit(opened->lengthInSamples);
				if (auto notes = TakeStore::read(entry.file, edit.frames()); !notes.shape.clips.empty())
					edit.restore(std::move(notes.shape));
				entry.seconds = static_cast<double>(edit.heard()) / opened->sampleRate;
				entry.edited = !edit.isWhole();
			}
			else
				continue; // not a sound, or not yet
			now.push_back(std::move(entry));
		}
		sort(now, TakeOrder::Newest);

		// Before its first take, the folder is not there: what counts is the disk it will be on.
		auto standing = folder;
		while (!standing.exists() && standing.getParentDirectory() != standing)
			standing = standing.getParentDirectory();
		const std::int64_t free = standing.exists() ? standing.getBytesFreeOnVolume() : -1;
		const bool is = folder.isDirectory();
		const std::lock_guard lock(guard);
		if (folder != place)
			return; // another one was asked for meanwhile
		const bool same = now == found && is == there.load() && free >> 24 == space.load() >> 24;
		found = std::move(now);
		there.store(is);
		space.store(free);
		if (!same)
			changes.fetch_add(1);
	}
}
