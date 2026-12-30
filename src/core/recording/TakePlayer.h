// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <mutex>
#include "core/recording/TakeDeck.h"

namespace instrument
{
	// Plays a take over what is heard, after the place where the master is recorded: a take never ends up in another one. Whatever is
	// asked, the sound glides. Asked for something else while it plays, one deck leaves while the other comes: there is never a hole.
	class TakePlayer final : private juce::Thread
	{
	public:
		TakePlayer() : juce::Thread("Take player") {}
		~TakePlayer() override { stopThread(-1); }

		void prepare(double sampleRate); // the audio is about to run: what was playing stops when its rate changes
		// The whole take, or what its program says of it, from a frame of what is heard.
		void play(const juce::File &take, std::shared_ptr<const TakeProgram> program = {}, std::int64_t start = 0, const FinishSettings &finish = {});
		void polish(const FinishSettings &finish); // of what is playing: it glides there
		void stop();
		void release();				// stops, and comes back once its file is closed: it can be renamed or deleted
		juce::File playing() const; // none at rest
		std::int64_t place() const; // the frame that is heard, in what is heard of the take
		double position() const { return static_cast<double>(place()) / juce::jmax(1.0, takeRate.load()); } // seconds

		void hearAlone(bool alone) { covers.store(alone); } // what is played falls silent while a take is heard
		void render(float *left, float *right, int frames);	// audio thread: adds to what is there

	private:
		struct Order
		{
			juce::File take;
			std::shared_ptr<const TakeProgram> program;
			std::int64_t start = 0;
			FinishSettings finish;
		};
		void run() override;
		void obey(const Order &order);
		TakeDeck &front() { return decks[static_cast<std::size_t>(at.load())]; }
		TakeDeck &back() { return decks[static_cast<std::size_t>(1 - at.load())]; }

		std::array<TakeDeck, 2> decks;
		std::atomic<int> at{0}; // the deck that is heard
		mutable std::mutex guard;
		Order wanted; // under `guard`
		std::atomic<unsigned> asked{0}, done{0}; // done: once the file it was about is open, or closed
		unsigned answered = 0;
		std::atomic<double> rate{0.0}, takeRate{0.0};
		std::atomic<bool> covers{false};
		float others = 1.0f; // audio thread: how much of what is played is heard
	};
}
