// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <vector>
#include "models/recording/TakeNotes.hpp"
#include "models/recording/TakeProgram.hpp"

namespace instrument
{
	// What was done to a take. The recording never changes: a list of clips says what is heard of it, and each gesture can be undone.
	// The clips that were not pasted, one after the other, are always the whole take.
	class TakeEdit
	{
	public:
		using Clips = std::vector<TakeClip>;
		struct Stretch
		{
			std::int64_t from = 0, to = 0;
			std::int64_t length() const { return to - from; }
		};
		using State = TakeShape;

		explicit TakeEdit(std::int64_t frames = 0);
		static bool holds(const State &state, std::int64_t frames); // whether it can be about a take of that length
		void restore(State state);									// as it was left, with nothing to undo

		const Clips &clips() const { return now.clips; }
		const TakeFades &fades() const { return now.fades; }
		const TakePolish &polish() const { return now.polish; }
		const State &state() const { return now; }
		std::int64_t frames() const { return recorded; }
		std::int64_t length() const; // of all its clips, those that are cut out included
		std::int64_t heard() const;
		bool isWhole() const { return now == State{{{0, recorded}}, {}, {}}; } // as it was played

		bool cut(Stretch where);
		bool keepOnly(Stretch where);
		bool silence(Stretch where);
		void copy(Stretch where);
		bool paste(Stretch where); // over it, what was there is cut out; at one place when it is empty
		std::int64_t copied() const;
		bool bringBack(std::int64_t at);  // the clip that is there, when it is cut out or silent
		Stretch clipAt(std::int64_t at) const; // empty when there is none
		void fade(TakeFades wanted); // within a gesture that began with grab()
		void polish(const TakePolish &wanted) { now.polish = wanted; } // likewise
		void grab() { held = now; }
		bool release(); // whether the gesture changed something
		void drop() { now = held; }
		bool startOver();

		bool undo() { return travel(past, future); }
		bool redo() { return travel(future, past); }
		bool canUndo() const { return !past.empty(); }
		bool canRedo() const { return !future.empty(); }

		// `original`: the take as it was played, over the same picture.
		TakeProgram program(bool original) const;
		std::int64_t heardOf(std::int64_t at, bool original) const; // from the picture to what is heard
		std::int64_t shownOf(std::int64_t at, bool original) const; // and back
		TakeFades heardFades() const; // no longer than what is heard

	private:
		static constexpr std::size_t MOST_STEPS = 500;
		using Change = std::function<Clips(Clips before, Clips inside, Clips after)>;
		Clips changed(Stretch where, const Change &change) const;
		bool keep(State next); // false when it is the same
		bool mark(Stretch where, const std::function<void(TakeClip &)> &change);
		bool travel(std::vector<State> &from, std::vector<State> &to);
		static void join(Clips &clips); // those that follow each other and are alike are one
		static bool sounds(const TakeClip &clip, bool original) { return original ? !clip.pasted : !clip.cut; }

		std::int64_t recorded;
		State now, held;
		Clips clipboard;
		std::vector<State> past, future;
	};
}
