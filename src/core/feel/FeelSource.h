// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <cmath>
#include <utility>
#include "core/feel/FeelConstants.hpp"
#include "models/feel/FeelRange.hpp"

namespace instrument
{
	// One source as the accompanists hear it: how firm and how busy its phrase is, against its own habits. A soft player who plays
	// harder is louder than a hard player who plays as usual. Efforts are read as odds, so that nuances never run into a wall.
	class FeelSource
	{
	public:
		// What is expected of a source before it is known, and what of its habits counts.
		struct Kind
		{
			double usual, mass; // an effort, and how many strokes that opinion is worth
			double share;		// of its habits, against that opinion
			double pace;		// what being busy adds, 0 when only the nuance counts
			double phrase;		// how long a stroke is remembered, in seconds
			double indifference; // moves smaller than this say nothing
			double given = 1.0;	 // what brings the odds of its sound to those of the hand
			double lenient = 0.0; // who always plays softly is no softer than usual: how many strokes hold the opinion that he does not
			double faintest = feel::FAINTEST;
		};
		static constexpr Kind HANDS{0.6, 60.0, 0.5, 0.6, feel::PHRASE, 0.0}, SOUND{0.35, 6.0, 1.0, 0.6, feel::PHRASE, 0.0},
			SCORE{0.6, 0.0, 1.0, 0.0, 3.0 * feel::PHRASE, 0.3},
			PLAYED{0.35, 60.0, 0.5, 0.6, feel::PHRASE, 0.0, feel::GIVEN, 16.0, feel::FAINTEST_HAND}; // hands heard by the sound they make: its scale is learnt with the first strokes

		static double odds(double effort) { return FeelRange::odds(effort); }
		static double effort(double odds) { return FeelRange::effort(odds); }

		explicit FeelSource(const Kind &its = HANDS) : kind(its), expected(reading(its.usual)), usual(expected), known(its.mass) {}

		void forget() { *this = FeelSource(kind); }
		// A new Play: the phrase is over, the habits stay.
		void rest()
		{
			weight = mean = strokes = heard = last = quiet = keyed = 0.0;
			struck = -1.0;
			drift = 0.0;
			sounding = false;
			told = true;
		}

		// Fingers that land together are one stroke, as strong as the firmest.
		void stroke(double at, double force, bool learns) { hit(at, reading(force), learns, 0.0); }
		// The same by its sound. key: how firm the key says it was; it speaks alone when what rings already covers the sound, 0.
		void played(double at, double sound, double key, bool learns)
		{
			hit(at, sound > 0.0 ? reading(sound) : expected + odds(key) - odds(HANDS.usual), learns, sound > 0.0 ? key : 0.0);
		}
		// The attack had not finished rising.
		void grow(double force) { amend(reading(force)); }

		// held: a key stays down. level: the effort of a sound that goes on, 0 without one. Only what moves in it speaks: a drone
		// is loud, and says nothing.
		void step(double dt, bool held, double level, bool learns)
		{
			const double kept = held ? feel::HELD * kind.phrase : kind.phrase;
			weight *= std::exp(-dt / kept);
			quiet += dt * kind.phrase / kept;
			if (learns && weight > feel::BREATH)
				busy *= std::exp(dt / feel::LEARNING * std::log(pace() / busy));
			if (level <= 0.0)
			{
				sounding = false;
				return;
			}
			const double now = reading(level);
			if (!std::exchange(sounding, true))
				drift = now;
			const double moved = std::max(0.0, now - drift); // a string that dies away is not a softer phrase
			drift += (now - drift) * (1.0 - std::exp(-dt / feel::PHRASE));
			const double news = dt * feel::SWELL * moved / (moved + feel::SWELLING);
			if (news <= 0.0)
				return;
			weight += news;
			if (moved > feel::SWELLING)
				quiet = 0.0;
			mean += news / weight * (now - mean);
		}

		// The energy of its phrase, 0 when it plays as it usually does, in odds of effort.
		double push() const
		{
			const double moved = mean - baseline() + kind.pace * std::log(pace() / busy);
			return std::copysign(std::max(0.0, std::abs(moved) - kind.indifference), moved);
		}
		// Of its last stroke alone.
		double accent() const { return last - baseline(); }
		// True once per stroke, when it stands out from its own phrase by that much. A phrase that grows is no string of accents.
		bool standsOut(double by) { return !told && last - ground > by && !std::exchange(told, true); }
		// 1 while a phrase goes on, then it fades. A source that is silent measures nothing: it does not say zero.
		double presence() const { return std::min(1.0, weight / feel::BREATH); }
		// The same for one whose energy nothing holds: a breath, no longer.
		double insists() const { return presence() * std::exp(-std::max(0.0, quiet - kind.phrase) / (feel::LETTING_GO * kind.phrase)); }
		double habit() const { return usual; }

	private:
		double reading(double force) const
		{
			const double e = std::clamp(force, kind.faintest, 1.0 - feel::FAINTEST);
			return kind.given * std::log(e / (1.0 - e));
		}
		void hit(double at, double now, bool learns, double key)
		{
			if (struck >= 0.0 && at - struck < feel::TOGETHER)
				return amend(now);
			if (keyed > 0.0)
				hearScale(last);
			if (learns && struck >= 0.0)
				learn(last);
			else if (known == 0.0)
				usual = now;
			// A silence between two phrases is a breath, not a slower hand.
			const double gap = struck < 0.0 ? 0.0 : std::min(at - struck, feel::PHRASE), fading = std::exp(-gap / feel::PACE);
			strokes = strokes * fading + 1.0;
			heard = heard * fading + gap;
			struck = at;
			quiet = 0.0;
			ground = weight > feel::BREATH ? std::max(mean, baseline()) : baseline();
			told = false;
			last = now;
			if ((keyed = key) > 0.0 && scales == 0.0)
				startScale(now);
			// A surprise reopens the opinion: what came before the accent weighs less.
			if (now - mean > feel::ACCENT)
				weight *= feel::REOPENED;
			weight += 1.0;
			mean += (now - mean) / weight;
		}

		double baseline() const { return expected + (kind.lenient > 0.0 && usual < expected ? 1.0 : kind.share) * (usual - expected); }
		// Strokes per second. Before enough of them are heard, its habit fills in.
		double pace() const { return (strokes + busy * feel::PACE_PRIOR) / (heard + feel::PACE_PRIOR); }
		void amend(double now)
		{
			if (weight <= 0.0 || now <= last)
				return;
			if (known == 0.0)
				usual = now;
			mean += (now - last) / std::max(1.0, weight);
			last = now;
			if (keyed > 0.0 && scales == 0.0)
				startScale(now);
		}
		// How loud this instrument is when it is played as people usually play.
		double ordinary(double sound) const { return sound - (odds(keyed) - odds(HANDS.usual)); }
		void startScale(double sound) { ground = expected = usual = ordinary(sound); }
		void hearScale(double sound)
		{
			scales = std::min(scales + 1.0, feel::SCALES);
			const double news = (ordinary(sound) - expected) / scales;
			expected += news;
			usual += news; // of the hand, against that instrument
		}
		void learn(double now)
		{
			known = std::min(known + 1.0, feel::HABITS);
			usual += (now - usual) / (kind.lenient > 0.0 && now < usual && usual <= expected ? std::min(known, kind.lenient) : known);
		}

		Kind kind;
		double expected, usual, known; // the habit, in odds, and how sure of it
		double weight = 0.0, mean = 0.0, last = 0.0, struck = -1.0;
		double strokes = 0.0, heard = 0.0, busy = feel::USUAL_PACE;
		double quiet = 0.0; // since its last stroke
		double drift = 0.0, ground = 0.0; // ground: what the last stroke rises from
		double keyed = 0.0, scales = 0.0;	// the key of the last stroke, 0 without one; how many told the scale
		bool sounding = false, told = true;
	};
}
