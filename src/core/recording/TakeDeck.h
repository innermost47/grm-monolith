// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <atomic>
#include <memory>
#include "core/recording/TakeReader.h"
#include "core/recording/TakeResampler.h"

namespace instrument
{
	// One reading of a take, ahead of what is heard. The thread of the player fills it, the audio thread empties it and never waits.
	class TakeDeck
	{
	public:
		TakeDeck();

		// The thread of the player. It is opened shut and silent; what it holds is only heard after enter().
		void open(std::unique_ptr<TakeReader> take, double sampleRate);
		bool fill();	// false when there is nothing to do
		void enter() { quiet.store(false); shut.store(false); gate.store(true); }
		void leave() { gate.store(false); } // it glides out
		void close();	// once it is silent, or nobody listens any more; its file is free again
		bool isOpen() const { return reader != nullptr; }
		bool hasLeft() const { return quiet.load(); }
		bool isOver() const { return finished.load() && quiet.load(); }

		std::int64_t heard() const { return passed.load(); } // frames, at the rate of the audio
		bool sounds() const { return !shut.load() && !quiet.load(); }
		void render(float *left, float *right, int frames); // audio thread: adds to what is there

	private:
		int produce(juce::AudioBuffer<float> &into, int frames); // at the rate of the audio

		juce::AbstractFifo fifo{1};
		juce::AudioBuffer<float> ring, source, made;
		std::unique_ptr<TakeReader> reader;
		std::unique_ptr<TakeResampler> resampler; // none when the take has the rate of the audio
		bool over = false;						  // all of it was read
		double rate = 0.0;

		std::atomic<bool> gate{false}, quiet{true}, shut{true}, inside{false}, finished{false};
		std::atomic<std::int64_t> passed{0};
		float gain = 0.0f; // audio thread, while it is let in
	};
}
