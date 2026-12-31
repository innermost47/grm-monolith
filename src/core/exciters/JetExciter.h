// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <random>
#include "core/engine/CoreConstants.hpp"
#include "core/exciters/Exciter.h"
#include "core/exciters/JetBand.h"
#include "core/exciters/SustainEnvelope.h"
#include "core/player/Player.h"

namespace instrument
{
	// Air jet against an edge (flute, recorder, organ flue): the jet follows the acoustic velocity of the
	// mouth after its travel delay and saturates on the edge. Hardness shortens the delay (overblowing).
	class JetExciter final : public Exciter
	{
	public:
		JetExciter();
		void noteOn(const ExcitationContext &context) override;
		void noteOff() override
		{
			envelope.release();
			player.let();
		}
		void slur() override { player.slur(); }
		void update(const ExcitationContext &context) override;
		double next(const DrivePoint &point) override;
		void playedBy(Musician &who) override { player.share(who.chest(0)); }
		bool isActive() const override { return envelope.isActive(); }
		double nasalSound() const override { return player.sniff(); }
		void stop() override
		{
			envelope.stop();
			player.leave();
		}

	private:
		SustainEnvelope envelope;
		float history[JET_MAX_DELAY_SAMPLES] = {};
		bool blownByMouth = false;
		int writeIndex = 0;
		JetDesign made; // as it sounds: its knobs glide under a held note
		int delaySamples = 1;
		double lead = 0.0, leadGoal = 0.0;	 // samples: how much sooner a pushed jet reaches the edge
		double late = 0.0, catchUp = 0.0;	 // samples: what the jet still has of the note the fingers have left, and what is kept of it
		double loud = 1.0, loudGoal = 1.0;	 // what a pushed breath and wider lips give, over the note as it was struck
		double glide = 1.0;					 // of both, over a sample
		double turn = 0.0;					 // of the vibrato, 0 to 1
		int since = 0, played = 0;			 // samples: from the last control, from the start of the note
		double heardFrom(double before) const; // what the pipe was that many samples ago
		double velocityScale = 1.0;
		double drive = 0.0;
		double edge = 1.0, offset = 0.0; // see JetDesign
		double centring = 0.0, centringStep = 0.0;
		// The jet's instability amplifies the fundamental and lets the harmonics pass by: two poles at the note it
		// speaks, whose lag is a part of the travel time.
		double listenKeep = 0.0, listenGain = 1.0, listened[2] = {};
		JetBand band;		  // instead of them, on a pipe without holes
		bool aims = false;	  // at a harmonic of such a pipe
		double loose = 0.0; // the air of a jet that has not found the edge
		double turbulence = JET_NOISE, chiff = 0.0, chiffStep = 0.0, swing = 0.0;
		double found = 0.0, finding = 0.0; // how far the jet has found the edge: until then all of it blows into the pipe
		double climbs = 0.0;			   // 1 as it leaps to a register, 0 once it holds it
		double reach = 1.0;				   // its speed over the one it is going to have, while the breath comes
		double noiseKeep = 0.0, noiseGain = 1.0, coloured = 0.0; // one-pole spectrum of unit power
		double noiseTurn = 0.0;									 // its cutoff, radians per sample
		void colour(double cutoff);
		double comes(double gain); // the breath of a flute, whose pressure swells: what there is of it
		std::minstd_rand rng;
		Player player{EXCITER_NOISE_SEED + 4};
		std::uniform_real_distribution<double> noise{-1.0, 1.0};
	};
}
