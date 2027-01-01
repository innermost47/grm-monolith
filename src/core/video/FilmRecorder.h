// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <juce_events/juce_events.h>
#include "core/recording/MasterRecorder.h"
#include "core/video/FilmWriter.h"

namespace instrument
{
	// Films the window of the application with what leaves the master, in the folder of the takes. Message thread, but for pass().
	class FilmRecorder final : private juce::AsyncUpdater
	{
	public:
		enum class State { Idle, Filming, Ending };
		explicit FilmRecorder(const MasterRecorder &takes) : takes(takes) {}
		~FilmRecorder() override;

		static bool possible(); // on this computer
		// The audio is about to run at that rate. Another rate is another film: this one ends, the next one goes on.
		void prepare(double sampleRate);
		// `window`: as the system knows it. False when it cannot: problem() says why.
		bool start(const juce::String &project, void *window);
		void stop(); // its file is whole a moment later
		void pass(const float *left, const float *right, int frames); // audio thread

		State state() const { return writer == nullptr ? State::Idle : ending ? State::Ending : State::Filming; }
		double seconds() const { return writer != nullptr ? writer->seconds() : 0.0; }
		juce::File file() const { return writer != nullptr ? writer->file() : juce::File(); }
		const juce::File &last() const { return made; }			// the last film that ended, until the next one
		const juce::String &problem() const { return trouble; } // of the last film, until the next one
		int changes() const { return version; }					// grows each time something of this is no more what it was

	private:
		void handleAsyncUpdate() override;
		void close();

		const MasterRecorder &takes;
		MasterFeed feed;
		FilmClock clock;
		std::unique_ptr<FilmWriter> writer; // after the feed, that it empties until its end
		double rate = 0.0, running = 0.0;	// of the audio, of the film
		bool ending = false, again = false; // again: the next one goes on
		juce::String played, trouble;
		void *seen = nullptr;
		juce::File made;
		int version = 0;
	};
}
