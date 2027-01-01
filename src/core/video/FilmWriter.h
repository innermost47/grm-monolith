// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <vector>
#include <juce_audio_basics/juce_audio_basics.h>
#include "core/recording/MasterFeed.h"
#include "core/recording/TakeResampler.h"
#include "core/video/FilmClock.h"
#include "core/video/WindowFilm.h"
#include "models/video/FilmEnd.hpp"

namespace instrument
{
	// One film on its way to its file, on a thread of its own: neither the sound nor the window ever waits for it. The sound comes in once
	// the window is seen, so that both begin together.
	class FilmWriter final : private juce::Thread
	{
	public:
		using Maker = std::function<std::unique_ptr<WindowFilm>(void *, const std::filesystem::path &, int, std::string &)>;
		// `changed`: called on its thread when it began, when it ended by itself and when its file is whole.
		FilmWriter(MasterFeed &feed, FilmClock &clock, void *window, const juce::File &target, double sampleRate, std::function<void()> changed);
		~FilmWriter() override; // writes what is left

		void end(); // no more is filmed; isDone() once its file is whole
		bool isDone() const { return done.load(); }
		FilmEnd why() const { return reason.load(); }
		const juce::String &said() const { return words; } // by the system, once it is done
		const juce::File &file() const { return target; }
		double seconds() const { return static_cast<double>(heard.load()) / rate; }

		static inline Maker maker = &WindowFilm::open; // a test has no window to film

	private:
		void run() override;
		void film();
		bool hear();			  // false when nothing was waiting
		void show(double until); // the pictures that are due
		void watchDisk();
		void give(FilmEnd what);

		MasterFeed &feed;
		FilmClock &clock;
		void *const window;
		const juce::File target;
		const double rate;
		const std::function<void()> changed;
		std::unique_ptr<WindowFilm> made;
		std::unique_ptr<TakeResampler> other; // when a film does not take that rate
		juce::AudioBuffer<float> block, turned;
		std::vector<std::int16_t> pcm;
		juce::String words;
		std::int64_t shown = 0, looked = 0; // the next picture; the sound when the disk was last looked at
		std::atomic<std::int64_t> heard{0};
		std::atomic<FilmEnd> reason{FilmEnd::None};
		std::atomic<bool> done{false};
	};
}
