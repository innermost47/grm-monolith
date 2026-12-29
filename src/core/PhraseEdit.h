// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "models/DrawnStep.hpp"
#include "models/TrackPattern.hpp"
#include "models/PhraseClip.hpp"
#include "models/SequencerGrid.hpp"

namespace instrument
{
	// The editor's operations on a phrase, free of any interface. Whatever writes into a stretch leaves the curve
	// outside it exactly as it was.
	class PhraseEdit
	{
	public:
		static PhraseLanes lane(int index) { return PhraseLanes{}.set(static_cast<std::size_t>(index)); }
		static PhraseLanes everyLane() { return PhraseLanes{}.set(); }

		// Adds a point and returns its index.
		static int insert(Phrase::Curve &curve, GesturePoint point);
		// Replaces [from, to] by `points` (times inside it), the outside kept.
		static void write(Phrase &phrase, int target, double from, double to, const Phrase::Curve &points);
		// Forgets the points and the notes starting in [from, to].
		static void erase(Phrase &phrase, PhraseLanes lanes, double from, double to);
		static PhraseClip copy(const Phrase &phrase, PhraseLanes lanes, double from, double to);
		static void paste(Phrase &phrase, const PhraseClip &clip, double at);
		// After tuning and sorting. Existing notes win over a new stroke.
		static bool unison(const PhraseNote &a, const PhraseNote &b);
		static void protectNotes(const Phrase &before, Phrase &after);
		// A clip of one curve, turned towards another lane of the same kind.
		static PhraseClip onLane(PhraseClip clip, int lane);
		// Changes the length; a loop over the whole phrase follows it, music beyond the edge waits for the next extension.
		static void resize(Phrase &phrase, double length);
		// Gives back to `after` the lanes that were locked `before` and still are.
		static void keepLocked(const Phrase &before, Phrase &after);
		// The scene's steps written as notes and repeated over `length`.
		static Phrase::Notes notesOf(const TrackPattern::Steps &steps, const SequencerGrid &grid, double length);
		// A phrase whose steps have changed from `before` to `after`: where a note stays, those of the hand stay as they were played, with
		// their chord and the force they are given now.
		static Phrase::Notes carriedOn(const Phrase &phrase, const std::vector<DrawnStep> &before, const std::vector<DrawnStep> &after, const TrackPattern::Steps &steps, const SequencerGrid &grid);
		// The phrase plays those notes: the slides of the steps stay slides, everything else rings together.
		static void takeSteps(Phrase &phrase, Phrase::Notes steps);
		// A phrase of them; a blank one when there is none.
		static Phrase fromSteps(const TrackPattern::Steps &steps, const SequencerGrid &grid);
		// The way back: its first notes, as far as the bars of the scene go, in the steps nearest to them. What a step has of its own (its curves, where
		// and how hard it is struck) stays.
		static void toSteps(const Phrase &phrase, TrackPattern::Steps &steps, const SequencerGrid &grid);
		// Whether the steps already say what it plays over their bars.
		static bool tells(const TrackPattern::Steps &steps, const Phrase &phrase, const SequencerGrid &grid);
		// Cuts the notes sounding at `time` in two.
		static void split(Phrase &phrase, double time);
		// Moves what starts in [from, to] by `quarters`; notes also by `semitones`, points by `travel`, their
		// distance to the middle of the stretch multiplied by `scale`.
		static void shift(Phrase &phrase, PhraseLanes lanes, double from, double to, double quarters, int semitones, float travel, float scale = 1.0f);
		// Brings the curve of a knob up by `by` in [from, to]; one that was not written yet starts flat, where the knob stands.
		static void raise(Phrase &phrase, int target, double from, double to, float by, float knob);
		// Drops the points a straight line replaces within `tolerance` (Douglas-Peucker).
		static Phrase::Curve simplify(const Phrase::Curve &points, float tolerance);

	private:
		struct Step
		{
			bool on = false, hold = false, slide = false;
			int note = 0;
			float velocity = 0.0f;
		};
		static std::vector<Step> overSteps(const Phrase &phrase, const SequencerGrid &grid);
		// Puts a point at `time` on the curve without changing its course.
		static void anchor(Phrase::Curve &curve, double time, bool held);
	};
}
