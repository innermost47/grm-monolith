// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <juce_audio_formats/juce_audio_formats.h>
#include "core/recording/LivePeaks.h"
#include "core/recording/MasterFeed.h"
#include "models/recording/TakeEnd.hpp"
#include "models/recording/TakeFormat.hpp"

namespace instrument
{
	// One take on its way to its file, on a thread of its own. The file can be read at any moment, whatever stops the application.
	class TakeWriter final : private juce::Thread
	{
	public:
		// `ended`: called on its thread when the disk takes no more.
		TakeWriter(MasterFeed &feed, const juce::File &target, TakeFormat format, double sampleRate, std::function<void()> ended);
		~TakeWriter() override; // writes what is left, then closes the file; the feed must be closed

		bool isOpen() const { return open; }
		const juce::File &file() const { return target; }
		double seconds() const { return static_cast<double>(frames.load()) / rate; }
		TakeEnd end() const { return why.load(); }
		const LivePeaks &peaks() const { return shape; }

		// The take ends before the disk is full. A test has no full disk: it asks for more room than there is.
		static inline std::atomic<std::int64_t> keptFree{recording::KEPT_FREE};

	private:
		void run() override;
		bool writeSome(); // false when nothing was waiting
		void save();
		void give(TakeEnd reason);

		MasterFeed &feed;
		const juce::File target;
		const double rate;
		const std::function<void()> ended;
		std::unique_ptr<juce::AudioFormatWriter> writer;
		juce::OutputStream *stream = nullptr; // the writer owns it
		juce::AudioBuffer<float> block;
		LivePeaks shape;
		bool open = false;
		int unsaved = 0; // frames since the file was last made whole
		std::atomic<std::int64_t> frames{0};
		std::atomic<TakeEnd> why{TakeEnd::None};
	};
}
