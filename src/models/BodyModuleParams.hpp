// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/CoreConstants.hpp"
#include "models/BodyDesign.hpp"
#include "models/DrumId.hpp"
#include "models/DrumPad.hpp"
#include "models/DrumStroke.hpp"
#include "models/ExciterType.hpp"
#include "models/FluteId.hpp"
#include "models/JingleId.hpp"
#include "models/LfoParams.hpp"
#include "models/LipGesture.hpp"
#include "models/MouthGesture.hpp"
#include "models/AirwayModes.hpp"
#include "models/VocalPlan.hpp"
#include "models/PluckPlan.hpp"
#include "models/MaterialId.hpp"
#include "models/ModuleGeom.hpp"
#include "models/PianoResponse.hpp"
#include "models/Singer.hpp"
#include "models/SnareParams.hpp"
#include "models/StringSet.hpp"
#include "models/StringBridge.hpp"
#include "models/WireLoss.hpp"
#include "models/Voicing.hpp"
#include "models/Breathing.hpp"

namespace instrument
{
	struct BodyModuleParams
	{
		// User settings
		int geom = GEOM_OFF;
		int material = MATERIAL_STEEL;
		int exciter = ExciterStrike;
		LipGesture lips;
		MouthGesture mouth;
		const AirwayModes *airway = nullptr; // the air of that mouth as it moves, set by the voice that sounds it
		VocalPlan vocal;
		PluckPlan pick;
		double harmonic = vocal::DEFAULT_PARTIAL; // F2 / F0 of an overtone voice
		double meend = 0.0; // sitar pull, as a share of the note's reach (MIDI pitch wheel)
		StringSet stringSet = GenericStrings;
		StringBridge stringBridge = FollowStringSet;
		double jawariCurve = 1.0;
		int jawariThread = 0;
		BodyDesign body; // under the bridge of a string
		int stringCourse = 0;
		Voicing voicing = Voicing::Poly;
		int drum = DrumFree;
		int jingles = JingleNone;
		int flute = FluteFree;
		int singer = SingerMan; // whose vocal tract it is
		Breathing breathing = EndlessBreath;
		int shakeCadence = 0; // see ShakeConstants
		DrumStroke stroke; // of the key being played (Drums)
		bool lidShadow = false, boardSolo = false;
		bool keytrack = true;	 // true: the body is scaled to play the note; false: it plays its own pitch
		bool sequencerEnabled = true;
		bool autoTanpura = false;
		int lowKey = MIDI_NOTE_MIN, highKey = MIDI_NOTE_MAX; // the keyboard's share of this module
		int bendRange = 0;	  // semitones of the pitch wheel, 0 for a module that ignores it
		double bend = 0.0;	  // semitones the player bends the sounding note, without changing string or bore
		int keyShift = 0; // semitones from the key to the note it plays
		bool hearsKey(int key) const { return keyboardEnabled && key >= lowKey && key <= highKey; }
		bool isPlayed() const { return keyboardEnabled || sequencerEnabled; }
		bool stemInRoom = false; // its separate output carries the room
		double noteDelay = 0.0; // s between a key and the module's answer
		bool softerIsLater = false; // the delay grows as the key is struck softer, none at full velocity
		bool onRelease = false; // a key plays the module as it comes back up
		bool keyboardEnabled = true; // whether MIDI keyboard notes excite this module directly
		double pitchOffset = 0.0; // semitones
		double size = 0.65;		 // m: string/bar length, membrane/plate/bell diameter, tube or vocal tract length
		double thickness = 0.001; // m: string diameter, bar/plate/membrane thickness, tube bore radius
		double tension = 80.0;	 // N (string) or N/m (membrane)
		double shape = 0.0;		 // 0..1, topology specific morph
		PianoResponse piano; // populated only when reading a solved piano scale
		double pos = 0.15;		 // excitation point, 0..1
		double pickup = 0.8;	 // listening point, 0..1
		double loss = 5e-4;		 // 1/Q of the fundamental
		double tilt = 0.0;		 // loss slope: <0 duller highs, >0 longer highs
		double detune = 0.0;	 // cents between the two halves of each mode doublet
		double force = 3.0;		 // excitation strength
		double hardness = 0.5;	 // 0..1, exciter specific (mallet hardness, plectrum, bow pressure...)
		double release = 0.5;	 // 0..1 damping applied when the note is released
		double outMix = 0.0;
		double pan = 0.0;
		double keySpread = 0.15; // signed keyboard pitch pan: -1 reverses, +1 follows low-left/high-right
		double distance = ROOM_SOURCE_DISTANCE_DEFAULT; // m, from the listener (asked: DirectPathDesign holds it in the room)

		// Material properties (from MaterialLibrary)
		double density = 7850.0;
		double young = 2e11;
		double poisson = 0.3;

		// Solved by the GRM network
		double physicalF0 = 0.0; // Hz, fundamental of the body at its own size
		double impedance = 1.0;	 // drive-point impedance (N.s/m), used for sympathetic coupling
		WireLoss wire;			 // of the string that sounds: with it, the usual loss and tilt are the wire's own
		double shorter = 1.0;	 // the times it is shorter than the open string of the instrument, once that has a body

		LfoParams lfo;
		LfoParams extraLfos[LFOS_PER_MODULE - 1];
		LfoParams &lfoAt(int slot) { return slot == 0 ? lfo : extraLfos[slot - 1]; }
		const LfoParams &lfoAt(int slot) const { return slot == 0 ? lfo : extraLfos[slot - 1]; }
		SnareParams snare; // the snare unit the body drives (membranes only)
		DrumPads pads; // of a drum whose keys are strokes
		bool pulledOff = false; // plucked by the finger that leaves it: `pos` is a share of what sounds, not of the whole string

		// Whether the player's own mouth makes the sound.
		bool usesMouth() const { return geom == GEOM_VOCAL_TRACT || (exciter == ExciterVoice && vocal.style != vocal::Legacy) || exciter == ExciterLips; }
		// Whether it is sealed on the instrument by the lips.
		bool pressesMouth() const { return exciter == ExciterLips && geom != GEOM_VOCAL_TRACT; }

		// Whether `next` is another instrument (a preset or a pattern sound was loaded) rather than this one being
		// edited: an edit moves one selector at a time.
		bool replacedBy(const BodyModuleParams &next) const
		{
			return (geom != next.geom) + (material != next.material) + (exciter != next.exciter) +
				(stringSet != next.stringSet) + (drum != next.drum) + (jingles != next.jingles) + (flute != next.flute) + (keyboardEnabled != next.keyboardEnabled) > 1;
		}

		// How far above the bore's own pitch the lips sound (semitones), negative below. A keytracked bore is
		// cut by as much, so that the drone and not the empty tube plays the note.
		double lipPull() const
		{
			return exciter == ExciterLips && isAirColumn(geom) ? LIPS_PULL_SEMITONES : 0.0;
		}
	};
}
