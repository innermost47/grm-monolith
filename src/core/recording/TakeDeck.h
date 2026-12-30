// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <atomic>
#include <memory>
#include "core/recording/TakeStream.h"
#include "core/recording/finish/TakeFinisher.h"

namespace instrument
{
	// One reading of a take, ahead of what is heard. The thread of the player fills it, the audio thread empties it and never waits.
	class TakeDeck
	{
	public:
		TakeDeck();

		// The thread of the player. It is opened shut and silent; what it holds is only heard after enter().
		void open(std::unique_ptr<TakeReader> take, double sampleRate, const FinishSettings &finish);
		bool fill();	// false when there is nothing to do
		void enter() { quiet.store(false); shut.store(false); gate.store(true); }
		void leave() { gate.store(false); } // it glides out
		void close();	// once it is silent, or nobody listens any more; its file is free again
		bool isOpen() const { return stream != nullptr; }
		void polish(const FinishSettings &finish); // any thread: it glides there
		bool hasLeft() const { return quiet.load(); }
		bool isOver() const { return finished.load() && quiet.load(); }

		std::int64_t heard() const { return passed.load(); } // frames, at the rate of the audio
		bool sounds() const { return !shut.load() && !quiet.load(); }
		void render(float *left, float *right, int frames); // audio thread: adds to what is there

	private:
		FinishSettings polished() const { return {touch[0].load(), touch[1].load(), touch[2].load(), touch[3].load()}; }
		int pull(int frames); // audio thread: from what waits, through its last touch, in `heardNow`

		juce::AbstractFifo fifo{1};
		juce::AudioBuffer<float> ring, made, heardNow;
		std::unique_ptr<TakeStream> stream;
		double rate = 0.0;
		TakeFinisher finisher;						// the audio thread, while it is let in
		int ahead = 0;								// audio thread: frames that go through it before the first that is heard
		int behind = 0;								// and as many after the last, for it to come out
		std::array<std::atomic<double>, 4> touch{}; // what it is asked for

		std::atomic<bool> gate{false}, quiet{true}, shut{true}, inside{false}, finished{false};
		std::atomic<std::int64_t> passed{0};
		float gain = 0.0f; // audio thread, while it is let in
	};
}
