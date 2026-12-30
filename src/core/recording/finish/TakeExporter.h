// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <mutex>
#include <juce_data_structures/juce_data_structures.h>
#include "models/recording/ExportFormat.hpp"
#include "models/recording/TakeRecipe.hpp"

namespace instrument
{
	// Makes a file of a finished take, on a thread of its own, one at a time: the music goes on. The file only takes its name once it is
	// whole; stopped, or on a full disk, nothing is left of it, and the one that stood there is still there. Message thread, but for its own.
	class TakeExporter final : private juce::Thread
	{
	public:
		explicit TakeExporter(juce::PropertySet &settings) : juce::Thread("Take exporter"), settings(settings) {}
		~TakeExporter() override { stopThread(-1); }

		ExportFormat format() const; // the one that was last chosen
		void choose(const ExportFormat &format);
		int qualityOf(ExportKind kind) const; // the one that was last chosen for it
		juce::File suggestion(const juce::File &take) const; // where it would go

		bool start(const TakeRecipe &recipe, const juce::File &target); // false when it cannot: problem() says why
		void stop() { signalThreadShouldExit(); }
		bool isBusy() const { return busy.load(); }
		bool holds(const juce::File &take) const { return isBusy() && job.take == take; }
		const juce::File &take() const { return job.take; }		// the last that was asked for
		const juce::File &target() const { return place; }
		double progress() const { return part.load(); } // 0..1
		juce::String problem() const;					// of the last one
		bool isMade() const { return !isBusy() && made.load(); } // the last one is there

		static juce::File usualFolder();

	private:
		void run() override;
		juce::String make(); // what to say, empty when it is done or stopped
		void say(const juce::String &problem);

		static constexpr const char *KIND_KEY = "exportKind", *QUALITY_KEY = "exportQuality", *RATE_KEY = "exportRate", *FOLDER_KEY = "exportFolder";
		static constexpr double MEASURED = 0.3; // the part of the way that measuring takes, when it must
		juce::PropertySet &settings;
		TakeRecipe job; // not touched while it is busy
		ExportFormat into;
		juce::File place;
		std::atomic<bool> busy{false}, made{false};
		std::atomic<double> part{0.0};
		mutable std::mutex guard; // of what follows
		juce::String trouble;
	};
}
