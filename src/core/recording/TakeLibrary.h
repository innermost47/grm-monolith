// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <mutex>
#include <vector>
#include <juce_audio_formats/juce_audio_formats.h>
#include "models/recording/TakeEntry.hpp"
#include "models/recording/TakeOrder.hpp"

namespace instrument
{
	// The takes of a folder and of those inside it, the latest first, read on a thread of its own: a thousand of them, or a slow
	// disk, never hold the window. It looks again every now and then, as files come and go by other hands.
	class TakeLibrary final : private juce::Thread
	{
	public:
		TakeLibrary();
		~TakeLibrary() override;

		// Looks at that folder, and leaves out the take that is being written.
		void look(const juce::File &folder, const juce::File &writing);
		void rest(); // nobody reads the list any more
		int version() const { return changes.load(); } // grows when what it says changes
		std::vector<TakeEntry> takes() const;
		std::int64_t bytesFree() const { return space.load(); } // -1 while it is not known
		bool isThere() const { return there.load(); }			// the folder

		static void sort(std::vector<TakeEntry> &takes, TakeOrder order);
		static const juce::AudioFormatManager &formats(); // those that can be read
		static std::unique_ptr<juce::AudioFormatReader> reader(const juce::File &take);

	private:
		void run() override;
		void read(const juce::File &folder, const juce::File &writing);

		mutable std::mutex guard; // of what follows
		juce::File place, busy;
		std::vector<TakeEntry> found;
		std::atomic<int> changes{0};
		std::atomic<std::int64_t> space{-1};
		std::atomic<bool> there{true}, watched{false};
	};
}
