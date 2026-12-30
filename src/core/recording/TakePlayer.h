// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <atomic>
#include <mutex>
#include <juce_audio_formats/juce_audio_formats.h>
#include "core/recording/TakeResampler.h"

namespace instrument
{
	// Plays a take over what is heard, after the place where the master is recorded: a take never ends up in another one. A thread
	// reads ahead, the audio thread never waits, and whatever is asked, the sound glides: it never starts nor stops at once.
	class TakePlayer final : private juce::Thread
	{
	public:
		TakePlayer();
		~TakePlayer() override;

		void prepare(double sampleRate); // the audio is about to run: what was playing stops
		void play(const juce::File &take);
		void stop();
		void release(); // stops, and comes back once its file is closed: it can be renamed or deleted
		juce::File playing() const; // none at rest
		double position() const { return static_cast<double>(heard.load()) / juce::jmax(1.0, rate.load()); } // seconds

		void render(float *left, float *right, int frames); // audio thread: adds to what is there

	private:
		void run() override;
		void open(const juce::File &take);
		void silence(); // the sound has gone and the audio thread keeps out; `ready` lets it in again
		bool fill();	// false when there is nothing to do
		int produce(juce::AudioBuffer<float> &into, int frames); // at the rate of the audio

		juce::AbstractFifo fifo{1};
		juce::AudioBuffer<float> ring, source, made;
		std::unique_ptr<juce::AudioFormatReader> reader;
		std::unique_ptr<TakeResampler> resampler; // none when the take has the rate of the audio
		juce::int64 next = 0;					  // frame of the take
		bool over = false;						  // all of it was read

		mutable std::mutex guard;
		juce::File wanted;			   // under `guard`
		std::atomic<unsigned> asked{0}, done{0}; // done: once the file it was about is open, or closed
		unsigned answered = 0;
		std::atomic<double> rate{0.0};
		std::atomic<juce::int64> heard{0};
		std::atomic<bool> gate{false}, finished{false}, quiet{true}, closed{true}, inside{false};
		float gain = 0.0f; // of the audio thread, or of the other one while it is closed
	};
}
