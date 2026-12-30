// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/engine/CoreConstants.hpp"
#include "models/feel/answer/HandedStroke.hpp"

namespace instrument
{
	// Between the score and the voices. The tracks ask for their strokes on the grid; the hand that plays them (LiveStrokes) says that one
	// comes later, or has already struck. Whatever is not told of goes straight through, and what was told and never comes is forgotten.
	// Audio thread, never allocates; one tick for each sample.
	class WrittenHands
	{
	public:
		void clear() { count = 0; }
		bool idle() const { return count == 0; }

		// The next stroke of this written key, asked for in about `within` samples, lands `later` samples after it is.
		void delay(int module, int key, bool chord, int later, int within) { add({module, key, chord, State::Expected, later, within + slack}); }
		// It has just struck: when its track asks for it, nothing more is to be done.
		void ahead(int module, int key, bool chord, int within) { add({module, key, chord, State::Struck, 0, within + slack}); }
		void prepare(double sampleRate) { slack = static_cast<int>(SLACK * sampleRate); }

		// True when the stroke is taken care of. `written`: its key in the score, `stroke` what it has become with what is heard.
		bool take(int module, int written, const HandedStroke &stroke);
		// The track lets go. True when that is for later, or for a stroke that was over.
		bool lift(int module, int key, bool chord);

		// `play` and `release` do it at once: (module, stroke), (module, key, chord).
		template <class Play, class Release>
		void tick(Play play, Release release)
		{
			for (int i = 0; i < count;)
			{
				auto &slot = slots[static_cast<std::size_t>(i)];
				if (--slot.left > 0)
				{
					++i;
					continue;
				}
				const auto done = slot;
				if (slot.state == State::Held && slot.length >= 0) // it was let go while it waited: it keeps its length
				{
					slot.state = State::Sounding;
					slot.left = slot.length;
					++i;
				}
				else
					remove(i);
				if (done.owes) // the stroke before it ends where this one lands
					release(done.module, done.key, done.chord);
				if (done.state == State::Held)
					play(done.module, done.stroke);
				else if (done.state == State::Struck || done.state == State::Sounding)
					release(done.module, done.key, done.chord); // nobody will
			}
		}

	private:
		enum class State
		{
			Expected, // told of, not asked for yet
			Struck,	  // played before it was asked for
			Held,	  // asked for, not played yet
			Sounding  // played, let go before it was
		};
		struct Slot
		{
			int module = 0, key = 0;
			bool chord = false;
			State state = State::Expected;
			int later = 0, left = 0; // samples; left: before something happens by itself
			int length = -1;		 // of a stroke that was let go while it waited
			bool owes = false;		 // the track let go of what came before it
			HandedStroke stroke;
		};
		void add(const Slot &slot)
		{
			if (count < static_cast<int>(slots.size()))
				slots[static_cast<std::size_t>(count++)] = slot;
		}
		void remove(int i) { slots[static_cast<std::size_t>(i)] = slots[static_cast<std::size_t>(--count)]; }
		static constexpr double SLACK = 0.010; // seconds: a tempo that moves meanwhile
		std::array<Slot, 32> slots{};
		int count = 0, slack = 1;
	};
}
