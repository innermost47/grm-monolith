// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"
#include "models/winds/AirwayModes.hpp"
#include "models/sequencer/BarClock.hpp"
#include "models/winds/Breathing.hpp"
#include "models/winds/BreathPlay.hpp"
#include "models/winds/JetDesign.hpp"
#include "models/winds/ReedDesign.hpp"
#include "models/winds/LipGesture.hpp"
#include "models/speech/Syllable.hpp"
#include "models/winds/MouthGesture.hpp"
#include "models/drums/ShakeCadence.hpp"
#include "models/winds/VocalPlan.hpp"
#include "models/strings/PluckPlan.hpp"
#include "models/piano/HammerSpec.hpp"

namespace instrument
{
	// What an exciter needs to know about the note it plays and the body it drives.
	struct ExcitationContext
	{
		double sampleRate = 48000.0;
		double frequency = 440.0;  // Hz, the note with the module's tuning applied
		double velocity = 1.0;	   // 0..1
		double force = 3.0;		   // module force knob
		double hardness = 0.5;	   // module hardness knob, 0..1
		double modalMass = 1.0;	   // kg, of the driven body
		double damping = 1.0;	   // 1/s, decay rate of the body's lowest mode
		double coupling = 1.0;	   // squared shape of the lowest mode at the excitation point
		double grainContact = SHAKE_COLLISION_SECONDS; // s, one grain on this body
		bool struckGrains = false;				 // hung in a drum, they answer its strokes
		bool flute = false; // blown by a mouth: an organ pipe has bellows
		JetDesign jet;		// of that flute
		BreathPlay blow;	// and of who blows it, its vibrato
		double push = 1.0;	  // how fast its jet goes, over the speed the note asks for
		double opening = 1.0; // of the lips, over the usual: the air that goes through at that speed
		double calmed = 1.0;  // what the hand leaves of the strength of its key
		double breath = 0.5;	   // of that flute, 0..1
		ShakeCadence shake;
		LipGesture lips;
		double lipSpread = 0.8; // MouthGesture::lips of that player
		double bore = 0.0; // m, radius of the tube the lips blow into, 0 for another body
		HammerSpec hammer{};
		double pianoAmount = 0.0;
		double handGrain = 0.0; // of its force while it lands (HandContact)
		double handSpeed = 0.0; // m/s, of a hand on a drum (0: none); the hammer is then that hand
		double handLevel = 1.0; // from the real drum's forces to the instrument's
		double handRest = 0.0;	// N.s/m, what the flesh of that hand resists when it stays on the head (0: it leaves)
		int strings = 1;
		double lipFrequency = 0.0; // Hz, the bore mode the lips lock to
		double lipPull = 1.0;	   // the drone's frequency over that mode's
		double lipTension = 1.0;   // what the hand adds to it: they are held tighter than the note asks for
		double lipEffort = -1.0;   // 0 to 1, how hard they are blown once the hand has the breath, negative as the key asks
		double lipBreath = 1.0;	   // of that pressure, what a breath controller lets through
		VocalPlan vocal;
		double sungEffort = -1.0; // 0 to 1, how hard that voice is pushed once the hand has the breath, negative as the key asks
		double sungBreath = 1.0;  // of that pressure, what a breath controller lets through
		int singer = 0; // who plays, whatever they blow
		Breathing breathing = EndlessBreath;
		BarClock bars;
		AirwayModes mouth; // of that person, for a sung voice or lips on an instrument
		double velum = 0.0; // m^2, open behind it on the nose
		bool drivenByFlow = false; // the body is that mouth: it takes the flow of the glottis
		PluckPlan pick;
		double swing = 1.0; // of a mallet: how much faster than its key asks it comes
		double gain = 1.0;	// of this stroke in the mix (ExciterRack)
		bool cane = false;		 // a reed that has a weight, of an instrument of the list
		ReedDesign reed;		 // of that instrument, as the lips hold it for this note
		double reedEffort = 0.5; // 0 to 1, how hard it is blown
		double reedLoad = 0.0;	 // N.s/m, what the pipe opposes to a sudden flow
		int harmonic = 0;		 // of a pipe without holes, the one the jet aims at; 0 for any other

		// Velocity a self-sustained exciter aims for (m/s): a fraction of what a strike of the same force gives
		// this body at its peak, so a held tone sits at a playing level, not at the strike's crest.
		double targetVelocity() const;
		double velocityOf(double playedForce, double playedVelocity) const; // the same for another stroke
		// Damping resistance of the body's lowest mode as felt at the excitation point, R = 2 sigma M / phi^2
		// (N.s/m): a self-sustained exciter needs the same loop gain wherever it plays the body.
		double resistance() const;
		// How hard the player plays, 0..1: the force knob on its own logarithmic scale, times the velocity. The
		// default force is a medium effort, as it is a medium strike.
		double effort() const { return effortOf(force, velocity); }
		static double effortOf(double force, double velocity);
		MouthGesture organs;	   // of a mouth that says words, as the player holds it
		double tractLength = 1.0; // over what that person was born with
		Syllable words;			   // what this note says
		double wordsLead = -1.0;   // s, before its vowel is wanted; negative: as soon as it can
		double sureness = 1.0; // of whoever blows a reed: times what the lungs give over the least that makes it speak (HesitantHand)
	};
}
