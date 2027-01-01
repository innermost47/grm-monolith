// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <array>
#include <map>
#include <memory>
#include <vector>
#include "models/gestures/GesturePoint.hpp"
#include "models/gestures/LfoTarget.hpp"
#include "models/rolls/BreathMark.hpp"
#include "models/rolls/PhraseAside.hpp"
#include "models/rolls/PhraseLanes.hpp"
#include "models/rolls/PhraseNote.hpp"
#include "models/rolls/SongDice.hpp"
#include "models/sequencer/Quantize.hpp"
#include "models/speech/Spelling.hpp"

namespace instrument
{
	// What a sequencer track plays instead of its steps: notes held at any moment and continuous curves of the
	// module's knobs. Its length has nothing to do with the scene's bar, and an empty stretch costs nothing.
	// Shared between threads as an immutable object (PhraseBank): edit a copy, arrange() it, publish it.
	struct Phrase
	{
		using Curve = std::vector<GesturePoint>;
		using Notes = std::vector<PhraseNote>;

		bool enabled = false; // its notes play in place of the steps
		double length = PHRASE_DEFAULT_QUARTERS;
		bool loop = true;
		double loopStart = 0.0, loopEnd = PHRASE_DEFAULT_QUARTERS;
		Notes notes;							// by start
		std::array<Curve, PHRASE_LANES> curves;	// by time, one a lane
		std::vector<BreathMark> breaths;		// where whoever blows breathes in, by time, never on each other (BreathMarks)
		std::vector<double> reach;				// latest end among notes 0..i (arrange)
		bool automates = false;					// its curves play even over the steps
		PhraseLanes locked;						// what no hand and no take changes any more
		bool drone = false;						// its pitch is written as a line, not note after note (PhraseLine)
		std::array<PhraseAside, 3> asides;		// piano, drone and paint while steps play
		bool chords = false;					// its overlapping notes ring together as under a keyboard; one line that slides otherwise
		Quantize quantize;						// the grid of what is played
		bool lent = false;						// an empty roll that nobody chose: what a blank pattern opens in (RollLender)
		bool diced = false;						// its notes are those the dice drew: they may be drawn again without a word

		// Outside the current length, never visited by playback or selection.
		Notes hiddenNotes;
		std::map<int, Curve> hiddenCurves;
		std::vector<BreathMark> hiddenBreaths;
		double savedLoopStart = 0.0, savedLoopEnd = 0.0; // custom loop cut by the edge

		bool flute = false; // written as a flute is played: its fingers, then its breath and its lips
		bool voice = false; // written as a voice sings: a syllable on each note, one after the other, notes that touch on one breath
		std::vector<SungWord> waiting{}; // words that have no note yet, in their order
		Spelling spelling = Spelling::Letters; // how its words are read when they are typed
		SongDice dice{}; // what its words were drawn with
		bool paint = false, detached = false, legacyLine = false;
		double paintStep = SEQ_STEP_IN_QUARTERS; // negative follows the bar
		// Prepared on publication. Two independent strokes can start on the same key.
		std::vector<int> anchors;
		bool flexible = false; // prepared with the anchors
		// Prepared once alongside the written score. No copies, allocation or scale lookup at playback.
		std::shared_ptr<const Phrase> ensemble;
		const Phrase &voices() const { return ensemble ? *ensemble : *this; }
		int anchor(const PhraseNote &note) const
		{
			return anchors.empty() ? note.note : anchors[static_cast<std::size_t>(&note - notes.data())];
		}

		Curve &curve(int target) { return curves[static_cast<std::size_t>(target)]; }
		const Curve &curve(int target) const { return curves[static_cast<std::size_t>(target)]; }

		// Sorts, keeps everything inside the phrase and prepares the search of the note sounding at a moment.
		void arrange();
		bool isUntouched() const;
		bool moves() const { return enabled || automates; } // its curves are heard
		bool hasCurves() const;
		bool looping() const { return loop && loopEnd > loopStart; }
		double paintGrid(double bar) const { return paintStep < 0.0 ? bar : paintStep; }
		bool drawnRoll() const { return drone || paint; }
		bool together() const { return drawnRoll() || (chords && !voice); } // one mouth says one word at a time
		// Earlier strokes reserve their key or physical string until they end.
		template <class Group>
		double audibleFrom(const PhraseNote &note, Group group) const
		{
			if (!drawnRoll())
				return note.start;
			double start = note.start;
			const int slot = group(note.note);
			if (slot < 0)
				return start;
			for (auto i = static_cast<std::size_t>(&note - notes.data()); i > 0 && reach[i - 1] > start; --i)
			{
				const auto &other = notes[i - 1];
				if (other.end() > start && group(other.note) == slot)
					start = other.end();
			}
			return start;
		}
		bool overlaps() const; // two of its notes at least (once arranged)

		// Position in the phrase after `elapsed` quarters. Negative before the start or after a phrase that ends.
		double fold(double elapsed) const;
		// Shows `visit` the notes sounding at `position`, the last one started first, until it answers false.
		template <class Visit>
		void eachSounding(double position, Visit visit) const
		{
			if (position < 0.0)
				return;
			auto it = std::upper_bound(notes.begin(), notes.end(), position, [](double t, const PhraseNote &n) { return t < n.start; });
			while (it != notes.begin())
			{
				--it;
				if ((it->end() > position && !visit(*it)) || reach[static_cast<std::size_t>(it - notes.begin())] <= position)
					return;
			}
		}
		// The note sounding at `position`: the last one started there (nullptr: silence).
		const PhraseNote *noteAt(double position) const;
		// The first moment after `position` where what sounds may change, or the loop turns.
		double nextChange(double position) const;

		// The end of what is played from `position` on, up to a rest of `shortest` quarters.
		double sentenceEnd(double position, double shortest) const;
		bool breathesIn(double position) const;
		// Quarters from `position` until a note is heard, over the seam of the loop too; negative when none comes.
		double untilNote(double position) const;

		// The knob's travel at `position`. A switch holds each value until its next point.
		static float valueAt(const Curve &curve, double position, bool held);

		bool operator==(const Phrase &other) const; // the same music, whoever wrote it
	};
}
