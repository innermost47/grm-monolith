// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// How a module's body is set into vibration. Values are stored in sessions: append only, never reorder.
	enum ExciterType
	{
		ExciterStrike = 0, // mallet, stick or hammer: nonlinear contact
		ExciterPluck = 1,  // finger or plectrum: initial displacement
		ExciterBow = 2,	   // stick-slip friction, sustained while held
		ExciterBlow = 3,   // air jet (flute), sustained while held
		ExciterReed = 4,   // pressure-controlled valve: reed or lips, sustained while held
		ExciterVoice = 5,  // glottal source (choir ensemble), sustained while held
		ExciterShake = 6,  // stochastic particle collisions (shakers, rattles)
		ExciterLips = 7    // outward lip valve with vocal tract and sung calls
	};

	constexpr int EXCITER_TYPE_COUNT = 8;

	// Gives the body one impulse per hit (strike, pluck, each grain of a shake) and leaves it ringing.
	constexpr bool isImpulsive(int exciter)
	{
		return exciter == ExciterStrike || exciter == ExciterPluck || exciter == ExciterShake;
	}

	// Keeps feeding the body while the key is held: the hand or the breath can press harder.
	constexpr bool drivesHeldNote(int exciter)
	{
		return !isImpulsive(exciter) || exciter == ExciterShake;
	}

	// Its air is a part of the body it blows into: that one is another without it.
	constexpr bool isBlown(int exciter)
	{
		return exciter == ExciterBlow || exciter == ExciterReed || exciter == ExciterVoice || exciter == ExciterLips;
	}

	// Plays the note itself: the pluck's push, the jet's delay and the glottis follow the note's frequency.
	constexpr bool readsNoteFrequency(int exciter)
	{
		return exciter == ExciterPluck || exciter == ExciterBlow || exciter == ExciterVoice || exciter == ExciterLips;
	}
}
