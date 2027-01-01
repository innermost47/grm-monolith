// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <juce_data_structures/juce_data_structures.h>
#include <juce_events/juce_events.h>
#include "core/recording/TakeWriter.h"
#include "models/recording/TakeOrder.hpp"

namespace instrument
{
	// Records what leaves the master, in stereo, in a file that is safe from its first second. Only the application has one: a host
	// records by itself. Message thread, but for the feed, that the audio thread fills.
	class MasterRecorder final : private juce::AsyncUpdater
	{
	public:
		explicit MasterRecorder(juce::PropertySet &settings) : settings(settings) {}
		~MasterRecorder() override;

		// The audio is about to run at that rate. Another rate is another file: the take ends, the next one goes on.
		void prepare(double sampleRate);
		bool start(const juce::String &project); // false when it cannot: problem() says why
		void stop();

		bool isRecording() const { return writer != nullptr; }
		double seconds() const { return writer ? writer->seconds() : 0.0; }
		const LivePeaks *peaks() const { return writer ? &writer->peaks() : nullptr; }
		juce::File file() const { return writer ? writer->file() : juce::File(); }
		const juce::String &problem() const { return trouble; } // of the last take, until the next one
		int finished() const { return ended; }					// grows with each take that ends

		TakeFormat format() const;
		void choose(TakeFormat format);
		TakeOrder order() const; // of the list
		void choose(TakeOrder order);
		juce::File folder() const;
		void choose(const juce::File &folder); // none: the usual one
		bool usualFolder() const { return folder() == defaultFolder(); }
		static juce::File defaultFolder();
		double secondsFree(std::int64_t bytes) const; // of a take in this format, at the least

		// A file of its own for what is about to be recorded, empty and nobody else's; none when there is no room for it: `why` says it.
		juce::File fresh(const juce::String &project, const juce::String &extension, juce::String &why) const;

		MasterFeed &feed() { return entry; }

	private:
		void handleAsyncUpdate() override; // the disk took no more
		void close();

		static constexpr const char *FORMAT_KEY = "takeFormat", *FOLDER_KEY = "takeFolder", *ORDER_KEY = "takeOrder";
		juce::PropertySet &settings;
		MasterFeed entry;
		std::unique_ptr<TakeWriter> writer; // after the feed, that it empties until its end
		double rate = 0.0, running = 0.0;	// of the audio, of the take
		juce::String played, trouble;		// the project it was started from
		int ended = 0;
	};
}
