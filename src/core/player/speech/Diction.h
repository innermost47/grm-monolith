// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/player/speech/OrganNetwork.h"
#include "models/speech/MouthOrder.hpp"
#include "models/speech/SpeechManner.hpp"

namespace instrument
{
	// From sounds and their times to what the organs do, one order a millisecond. It knows what is said now and what is already known to come: the mouth
	// prepares the next sound while it makes this one, as much as it was told of it.
	class Diction
	{
	public:
		static constexpr int MOUTH_ITSELF = -2; // a vowel that is no sound of the table: where the player holds the organs
		static constexpr double UNKNOWN = 1e9;	// s: a sound that lasts until told otherwise
		void start(int person, OrganNetwork &shared); // a mouth at rest, and where its movements are worked out
		void say(const SoundOnTime &sound); // after the last one
		void end(double seconds);			// nothing more after that: what was to come is forgotten, what sounds then stops there
		void clear() { end(now()); }
		// How the player holds the mouth: where a vowel without a name stands. The height of the larynx, the soft palate and the ring of the tube are theirs whatever is said.
		// `opens`: how much further than its vowel the jaw goes, of its travel.
		void hold(const MouthGesture &organs, double opens = 0.0);
		void speaks(const SpeechManner &how); // how clearly it speaks
		double now() const { return 0.001 * clock; } // s, since start()
		const MouthOrder &next(const GlottisNow &glottis); // the order of the coming millisecond
		bool speaks() const; // something is said now, or about to be
		int sound() const; // the one of this millisecond, or -1
		double until() const { return count > 0 ? 0.001 * lines[count - 1].to : 0.0; } // s, the end of all that is known

	private:
		static constexpr int MOST_SOUNDS = 32, HOP = 40; // ms
		// Flesh: twice slowed.
		struct Slow
		{
			double first = 0.0, now = 0.0;
			double next(double goal, double milliseconds);
		};
		struct Line
		{
			SoundOnTime sound;
			int from, to;
			int first = -1, second = -1;
			double mix = 0.0;
			bool unvoiced = false; // includes a consonant carrying the breath of the preceding one
			void shape(const SpeechManner &how);
			template <typename F> void gestures(F take) const
			{
				if (mix < 1.0)
					take(first, 1.0 - mix);
				if (mix > 0.0)
					take(second, mix);
			}
		};
		void plan();
		int startOf(int line) const; // ms, when its stroke sets out: in a cluster, during the one before
		void claimBody(const Line &line, int sound, double share);
		void claimStroke(int line, int with, int sound, double share);
		double gapAt(int ms, const GlottisNow &glottis) const;
		const Line *lineAt(int ms) const;
		const SpokenSound *consonantAt(int ms) const;
		const SpokenSound *beating(int with, double &roll) const; // the sound now near whose shutter the breath beats

		int who = 0, count = 0, clock = 0, planned = 0, plannedFrom = 0;
		bool fresh = true, stale = true;
		Line lines[MOST_SOUNDS];
		MouthGesture knobs;
		double opened = 0.0;
		OrganNetwork *network = nullptr; // used again for each group of organs
		// The way ahead, and what was done just before.
		struct Way { double at[HOP] = {}; OrganNetwork::Past past; };
		Way body[5], palate, shut[SHUTTERS], shape[SHUTTERS][4];
		bool busy[SHUTTERS] = {};
		SpeechManner manner;
		Slow tongue, gap, flow, edges, room, oral;
		int edging = ShutTip; // what shuts the middle while the air goes by its edges
		double gapBefore = 0.0, gapNow = 0.0;
		MouthOrder order;
	};
}
