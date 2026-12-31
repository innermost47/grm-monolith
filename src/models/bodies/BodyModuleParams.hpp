// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"
#include "models/bodies/BodyDesign.hpp"
#include "models/drums/DrumId.hpp"
#include "models/drums/DrumPad.hpp"
#include "models/drums/DrumStroke.hpp"
#include "models/bodies/ExciterType.hpp"
#include "models/winds/FluteId.hpp"
#include "models/drums/JingleId.hpp"
#include "models/gestures/LfoParams.hpp"
#include "models/winds/LipGesture.hpp"
#include "models/winds/MouthGesture.hpp"
#include "models/winds/AirwayModes.hpp"
#include "models/winds/BreathPlay.hpp"
#include "models/winds/JetDesign.hpp"
#include "models/winds/ReedDesign.hpp"
#include "models/winds/ReedId.hpp"
#include "models/winds/VocalPlan.hpp"
#include "models/strings/PluckPlan.hpp"
#include "models/bodies/MaterialId.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "models/piano/PianoResponse.hpp"
#include "models/modules/PlaceParams.hpp"
#include "models/winds/Singer.hpp"
#include "models/drums/SnareParams.hpp"
#include "models/strings/StringSet.hpp"
#include "models/strings/StringBridge.hpp"
#include "models/piano/WireLoss.hpp"
#include "models/midi/Voicing.hpp"
#include "models/winds/Breathing.hpp"

namespace instrument
{
	// A GRM module: what sounds there, in the place it holds.
	struct BodyModuleParams : PlaceParams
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
		int matter = -1; // of every string of that set, MaterialId, or as it is built with them (courses::AS_BUILT)
		StringBridge stringBridge = FollowStringSet;
		double jawariCurve = 1.0;
		int jawariThread = 0;
		BodyDesign body; // under the bridge of a string
		bool felt = false; // struck by the hammer of a piano, whatever the strings (hammer::Felt)
		int stringCourse = 0;
		Voicing voicing = Voicing::Poly;
		int drum = DrumFree;
		int jingles = JingleNone;
		int flute = FluteFree;
		JetDesign jet;	  // of that flute
		BreathPlay blow;  // of who plays it
		int singer = SingerMan; // whose vocal tract it is
		Breathing breathing = EndlessBreath;
		int shakeCadence = 0; // see ShakeConstants
		DrumStroke stroke; // of the key being played (Drums)
		bool lidShadow = false, boardSolo = false;
		bool keytrack = true;	 // true: the body is scaled to play the note; false: it plays its own pitch
		bool autoTanpura = false;
		int bendRange = 0;	  // semitones of the pitch wheel, 0 for a module that ignores it
		double bend = 0.0;	  // semitones the player bends the sounding note, without changing string or bore
		bool onRelease = false; // a key plays the module as it comes back up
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
		double keySpread = 0.15; // signed keyboard pitch pan: -1 reverses, +1 follows low-left/high-right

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
		int reedKind = ReedPlain;
		ReedDesign reed; // of that instrument
		double pullLeft = 0.0; // semitones, what a held note still has of the pipe it was cut for (PullGlide)
		double lipsFreed = 0.0; // 0 to 1, of the room the wheel gives the reed (BreathPlay::wheelFrees)
		bool pulledOff = false; // plucked by the finger that leaves it: `pos` is a share of what sounds, not of the whole string

		// Whether the player's own mouth makes the sound.
		bool usesMouth() const { return geom == GEOM_VOCAL_TRACT || (exciter == ExciterVoice && vocal.style != vocal::Legacy) || exciter == ExciterLips; }
		// Whether it is sealed on the instrument by the lips.
		bool pressesMouth() const { return exciter == ExciterLips && geom != GEOM_VOCAL_TRACT; }

		// Whether `next` is another instrument (a preset or a scene sound was loaded) rather than this one being
		// edited: an edit moves one selector at a time.
		bool replacedBy(const BodyModuleParams &next) const
		{
			return (geom != next.geom) + (material != next.material) + (exciter != next.exciter) +
				(stringSet != next.stringSet) + (drum != next.drum) + (jingles != next.jingles) + (flute != next.flute) + (reedKind != next.reedKind) + (keyboardEnabled != next.keyboardEnabled) > 1;
		}

		// Whether `next` is not this body with other numbers: another one, or other strings, or strings on something else.
		bool turnedInto(const BodyModuleParams &next) const
		{
			return geom != next.geom || keytrack != next.keytrack || (geom == GEOM_MEMBRANE && drum != next.drum) || (geom == GEOM_BELL && jingles != next.jingles)
				|| (isAirColumn(geom) && (flute != next.flute || reedKind != next.reedKind || jet.pipes != next.jet.pipes || jet.natural != next.jet.natural))
				|| (geom == GEOM_STRING && (stringSet != next.stringSet || matter != next.matter || stringBridge != next.stringBridge || jawariThread != next.jawariThread
					|| body.kind != next.body.kind || body.carrier != next.body.carrier));
		}

		// How far above the bore's own pitch the lips sound (semitones), negative below. A keytracked bore is
		// cut by as much, so that the drone and not the empty tube plays the note.
		double lipPull() const
		{
			return exciter == ExciterLips && isAirColumn(geom) ? LIPS_PULL_SEMITONES : 0.0;
		}
	};
}
