// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cstdint>
#include <functional>
#include <optional>
#include <vector>
#include "models/rolls/Phrase.hpp"
#include "models/sequencer/SequencerGrid.hpp"

namespace instrument
{
	// The dice of a song at work: lines said in its tongue, one syllable a note, that answer the lines it leaves alone.
	class SongDicer
	{
	public:
		static constexpr int EVERY = -1, STANZA = 4; // all the lines; how many come at once under them
		struct Time
		{
			SequencerGrid grid;
			double pace = 2.0; // quarters a second
		};
		using Lines = std::vector<std::optional<std::vector<SungWord>>>; // none: that line stays as it is

		static void tongue(Phrase &phrase, std::uint32_t seed); // another one; the words that are there stay until a verse is drawn
		// Another verse, or that line alone. A phrase that has no tongue takes one.
		static void roll(Phrase &phrase, const Time &time, std::uint32_t seed, int only = EVERY);
		static Lines verse(const Phrase &phrase, const Time &time, std::uint32_t seed, int only = EVERY);
		// Four more under those that are written, which stay. They are longer than the roll, maybe: then they wait for its notes, and the keys
		// sing them already. Returns the first of them.
		static int more(Phrase &phrase, const Time &time, std::uint32_t seed);
		static bool hasRoom(const Phrase &phrase, const Time &time) { return under(phrase, time) < SungWord::MOST_LINES; }

	private:
		static int under(const Phrase &phrase, const Time &time); // the line after the last that says something
		struct Asked
		{
			int lines = 0;
			std::function<bool(int)> stays, always; // that line is left alone; it says something even where the roll is silent
		};
		static Lines answer(const Phrase &phrase, const Time &time, std::uint32_t seed, const Asked &asked);
		static void put(Phrase &phrase, const Time &time, const Lines &lines);
	};
}
