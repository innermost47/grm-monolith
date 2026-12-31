// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/player/BreathConstants.hpp"
#include "core/player/Chest.hpp"
#include "core/player/BreathVariety.h"
#include "core/player/ChestMuscles.h"
#include "core/player/Inhalation.h"
#include "core/player/NasalValve.h"
#include "models/sequencer/BarClock.hpp"
#include "models/winds/AirAsked.hpp"
#include "models/winds/Breathing.hpp"

namespace instrument
{
	// The air of one player. It is spent by whatever they blow, the push weakens as it runs out, and they breathe in when
	// it no longer holds the note, or with the music: through the nose while their cheeks go on or, for a singer, who has
	// no cheeks to blow with, in a short silence.
	class Lungs
	{
	public:
		// `share` of the vital capacity: a section does not breathe in all together.
		explicit Lungs(unsigned seed) : depths(seed) {}
		void share(Chest *whose) { common = whose; } // the air of somebody who plays other notes too
		void fill(int person, double share, double sampleRate);
		void setHabit(Breathing breathing, bool withCheeks) { habit = breathing; cheeked = withCheeks; }
		void count(const BarClock &clock); // when the next breath in time is due
		void aim(double pressure); // Pa, what the note asks for
		// The instrument itself asks for `times` that pressure now: the lips have moved, the player blows as they did.
		void accompany(double times) { pressure *= pressure > 0.0 ? times : 1.0; }
		// An accent: `more` of the pressure of the note, for a moment. The belly gives it with all its strength, not with what it can
		// hold, and nobody runs out of breath for it.
		void lean(double more) { leaned = more; }
		void hurry(); // a new note under the same breath: it cuts short the one they were taking
		void let(); // the note is over, though it may still die away: short of air, they snatch some there
		double push(bool ready); // Pa over this sample, negative while breathing in, held back until the throat is `ready`
		void sniff(bool wanted); // once each time it is wanted, whatever the lungs and the music say
		double give(const AirAsked &note); // what blows an instrument over this sample: the share of that pressure there is, none while breathing in
		void spend(double flow); // m^3/s over this sample, negative inwards; the cheeks give it while the nose draws
		void rest(); // one sample with nothing to play
		bool inhaling() const { return breathingIn; }
		bool sniffing() const { return breathingIn && (aside || (habit == CircularBreath && cheeked)); } // through the nose, the cheeks blow
		double drawn() const { return through; } // m^3/s, by that nose
		double gasped() const { return drawnIn; } // the same by the mouth of someone who blows
		static double gasp(double pull); // m^3/s, what Pa draw through an open mouth
		double pulling(double effort) const; // Pa, by the diaphragm
		double air() const { return chest().volume / capacity; }
		double lasted() const { return chest().sung; } // s, since they began their last note
		bool byTheNose() const { return breathingIn && chest().nosed; }

	private:
		Chest &chest() { return common != nullptr ? *common : alone; }
		const Chest &chest() const { return common != nullptr ? *common : alone; }
		bool follows() const { return chest().draws != nullptr && chest().draws != this; } // the breath is drawn in another note
		void answer(); // to the notes that have begun
		bool settled() const; // the note has been heard for long enough to be left
		bool due() const;
		bool byNose() const { return habit == CircularBreath && (cheeked || timed); }
		double easiest() const; // m^3/s, the fastest they draw without strain
		bool byCheeks() const { return cheeked && (aside || byNose()); } // they blow while the nose draws
		double room() const; // s, for the next breath in at most
		double usual() const; // and as a rule
		void plan(double wantedBack); // m^3
		void inhale(bool nosed);
		void snatch(); // hard, in the time there is before the next note
		bool scarce() const; // the note is over, and there is little air
		double left() const; // s, to the note that comes: as it is written, or if they follow each other as the last two did
		Breathing habit = EndlessBreath;
		double dt = 1.0 / 48000.0;
		double capacity = 1.0; // m^3
		Chest alone{1.0}, *common = nullptr;
		ChestMuscles muscles;
		NasalValve nose;
		double wanted = 0.0, pressure = 0.0; // Pa
		double leaned = 0.0;
		double through = 0.0; // m^3/s, the nose
		double mouthful = 1e-4, cheeks = 1e-4; // m^3, the air of the mouth when full, and now
		double spending = 1e-4; // m^3/s, lately
		double throat = 0.0; // m^3/s per root of Pa, of a singer's way in, 0 until it is known
		double drawnIn = 0.0; // m^3/s, by the mouth
		BreathVariety depths;
		double depth = 1.0; // of the next breath, against the usual
		double litres = 0.0, seconds = 0.0; // m^3 and s, planned for it
		double wait = 0.0, beat = 0.5; // s, to the beat the next breath ends on, and between two
		bool timed = false, lasts = false, aside = false, asking = false, cheeked = true, breathingIn = false, asked = false;
		bool begun = true, over = false; // the note: just now, and let go
		double gone = 0.0; // s, since then
		bool throatNosed = false;
		unsigned answered = 0;
		double sung = 0.0; // s, since the last note of this person began
	};
}
