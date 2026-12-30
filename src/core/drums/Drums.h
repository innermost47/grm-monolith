// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include "models/bodies/BodyModuleParams.hpp"
#include "models/piano/HammerSpec.hpp"

namespace instrument
{
	// What the keys mean to a module that is a drum (DrumId on the membrane).
	class Drums
	{
	public:
		// Without key tracking the keys are strokes on one head, which every stroke shares.
		static bool playsStrokes(const BodyModuleParams &params);
		static bool answers(const BodyModuleParams &params, int key);
		// The sixteen keys a player can change, from C1; elsewhere on the keyboard, the first twelve again.
		static int padOf(int key);
		static int strokeOf(const DrumPads &pads, int pad); // of the drum, from its C; -1 for a silent pad
		static std::string strokeId(int drum, const DrumPads &pads, int pad); // what a name is given to
		static DrumStroke padStroke(int drum, const DrumPads &pads, int pad);
		static DrumStroke stroke(const BodyModuleParams &params, int key);
		static DrumStroke openStroke(int drum); // the one it rings with, when its keys are notes
		// The hand of this stroke, its mass 0 when the module is not struck by one.
		static HammerSpec hand(const BodyModuleParams &params, double firmness);
		static double handRest(const BodyModuleParams &params); // N.s/m, 0 when the hand leaves
		static bool struckByHand(const BodyModuleParams &params);
		static double handSpeed(const BodyModuleParams &params, double velocity);
		static double handLevel(const BodyModuleParams &params);
		// Of the contact, against the head's.
		static double patch(const BodyModuleParams &params);
		// The hand still on the head this long after its stroke: as long as its key is held, and a moment more.
		// Semitones the heel of the hand has added so far.
		static double bend(const DrumStroke &stroke, double seconds);
		static bool bending(const DrumStroke &stroke, double seconds);
		static bool rests(const DrumStroke &stroke, bool held, double seconds);
		static double radius(const BodyModuleParams &params); // m, 0 for a body that is no hand drum
		static int keyOf(int semitone); // in the octave, 0 for C
		static const DrumStroke &strokeAt(int drum, int semitone);
		// Where the hand really lands, 0 centre .. 1 rim, for a Strike Point; and the Strike Point that sends it there.
		static double landing(const DrumStroke &stroke, double strikePoint);
		static double strikePoint(const DrumStroke &stroke, double landing);
	};
}
