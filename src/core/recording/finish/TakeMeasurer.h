// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <deque>
#include <mutex>
#include <optional>
#include <juce_core/juce_core.h>
#include "models/recording/TakeNotes.hpp"
#include "models/recording/TakeRecipe.hpp"

namespace instrument
{
	// Measures the takes on a thread of its own, one after the other: nothing waits for it. Asked again about the same take, what it was
	// finding is of no use any more.
	class TakeMeasurer final : private juce::Thread
	{
	public:
		TakeMeasurer() : juce::Thread("Take measurer") {}
		~TakeMeasurer() override { stopThread(-1); }

		struct Answer
		{
			juce::File take;
			TakeShape shape; // what it is about
			TakeLevels levels;
		};
		void ask(const TakeRecipe &recipe, const TakeShape &shape);
		void forget(const juce::File &take); // and comes back once its file is closed
		std::optional<Answer> answer();		 // the next one that was found, once

	private:
		struct Ask
		{
			TakeRecipe recipe;
			TakeShape shape;
		};
		void run() override;

		std::mutex guard; // of what follows
		std::deque<Ask> asked;
		std::deque<Answer> found;
		juce::File reading;
		std::atomic<bool> drop{false}; // what it is finding
	};
}
