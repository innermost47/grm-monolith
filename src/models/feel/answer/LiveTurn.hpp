// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/engine/CoreConstants.hpp"
#include "models/feel/Exchange.hpp"
#include "models/sequencer/PatternId.hpp"

namespace instrument
{
	// What Feel made of a pattern the last time round: what the interface shows, and what can be kept.
	struct LiveTurn
	{
		struct Note
		{
			double at = 0.0, length = 0.0; // quarters, from the start of the pattern
			int key = 0;
			float velocity = 0.0f;
			bool operator==(const Note &o) const { return at == o.at && length == o.length && key == o.key && velocity == o.velocity; }
		};
		PatternId pattern;
		std::array<Note, SEQ_CAPACITY> notes{};
		int count = 0;
		std::array<Note, SEQ_CAPACITY> accents{}; // written strokes, as firm as the figure of another musician made them
		int accented = 0;
		std::array<Note, Exchange::MOST> answers{}; // what he plays alone, when a phrase has stopped dead: it belongs to the moment, nothing keeps it
		int answered = 0;
		double loop = 0.0; // quarters, after which it comes back
		unsigned stamp = 0; // another one each time something has changed

		void add(const Note &one)
		{
			if (count < static_cast<int>(notes.size()))
				notes[static_cast<std::size_t>(count++)] = one;
		}
		void accent(const Note &one)
		{
			if (accented < static_cast<int>(accents.size()))
				accents[static_cast<std::size_t>(accented++)] = one;
		}
		void answer(const Note &one)
		{
			if (answered < static_cast<int>(answers.size()))
				answers[static_cast<std::size_t>(answered++)] = one;
		}
		bool empty() const { return count == 0 && accented == 0; }
		auto begin() const { return notes.begin(); }
		auto end() const { return notes.begin() + count; }
	};
}
