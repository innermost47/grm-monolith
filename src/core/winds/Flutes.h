// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/bodies/BodyModuleParams.hpp"
#include "models/bodies/ScalingLaw.hpp"
#include "models/midi/HandControls.hpp"
#include "models/winds/AirAsked.hpp"
#include "models/winds/FluteFingers.hpp"
#include "models/winds/FluteId.hpp"
#include "models/winds/FluteSpec.hpp"

namespace instrument
{
	// Whether a module is a flute, blown by a mouth, and how its pipe follows the notes. What it is made of is in its own knobs.
	class Flutes
	{
	public:
		static bool is(int geom, int exciter, int flute); // false for an organ pipe, which has bellows, or another body
		static bool is(const BodyModuleParams &params) { return is(params.geom, params.exciter, params.flute); }
		// One pipe for each note, side by side: a breath cannot slide from one to the next.
		static bool separatePipes(const BodyModuleParams &params) { return params.jet.pipes && !params.jet.natural && is(params); }
		// A single pipe without holes, that only speaks its harmonics (fujara, seljefloyte): all of them open, the odd ones stopped.
		static bool natural(const BodyModuleParams &params) { return params.jet.natural && params.keytrack && is(params); }
		static double ownNote(const BodyModuleParams &params); // Hz, of that pipe
		static int harmonic(const BodyModuleParams &params, double hz); // the one a player aims at for that note
		static FluteFingers fingers(const BodyModuleParams &params);	// what it gives to whoever writes for it
		// How fast the hand makes the jet go, over what the note asks for, and how wide it opens the lips, over the usual.
		static double push(const BodyModuleParams &params, const HandControls &hand, double velocity);
		static double opening(const BodyModuleParams &params, const HandControls &hand, double velocity);
		// How long the jet takes from the lips to the edge, in periods of the note: up to half hardness it speaks the fundamental, above
		// it the player overblows towards the octave.
		static double periods(double hardness);
		// The speed that brings the jet to the edge in time for the note (m/s), and what blowing `push` times as fast through lips
		// open `opening` times as wide asks of the player: whoever plays louder, harder or with wider lips has spent more air.
		static double jetSpeed(const JetDesign &jet, double hz, double periods);
		static AirAsked air(const JetDesign &jet, double speed, double push, double opening, double velocity);
		// The strength of its note over that of its key, once the hand has taken the breath over (BreathHand).
		static double calmed(const BodyModuleParams &params, const HandControls &hand, double velocity);
		// How far a key struck that hard already aims at the next harmonic, from 0 to 1.
		static double leap(const BodyModuleParams &params, double velocity);
		// Length of the pipe with every hole closed (m).
		static double length(const FluteSpec &spec);
		// Finger holes shorten one pipe: the bore stays, only the length plays the note.
		static ScalingLaw scaling(const BodyModuleParams &params, ScalingLaw law);

	private:
		static HandControls onBreath(const BodyModuleParams &params, HandControls hand); // the wheel left out when it does not blow
		static double aimed(const BodyModuleParams &params, const HandControls &hand, double velocity); // what the hand leaves of leap()
	};
}
