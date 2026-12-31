// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <bitset>
#include <array>
#include <limits>
#include <utility>
#include "core/piano/LidFilter.h"
#include "core/bodies/Bell.h"
#include "core/winds/FingerSlide.h"
#include "core/winds/GluedFilm.h"
#include "core/winds/PullGlide.h"
#include "core/drums/HeadRadiation.h"
#include "core/engine/CoreConstants.hpp"
#include "core/gestures/GesturePlayer.h"
#include "core/gestures/GestureSource.h"
#include "core/engine/GlidingValue.h"
#include "core/gestures/KnobGlide.h"
#include "core/bodies/ResonatorBank.h"
#include "core/midi/TouchConstants.hpp"
#include "models/feel/FeelMotion.hpp"
#include "core/tuning/Tuning.h"
#include "core/drums/SnareBed.h"
#include "core/drums/StrokeScale.h"
#include "core/strings/sympathetic/AnsweringThreads.h"
#include "core/bodies/SympatheticCoupling.h"
#include "core/exciters/ExciterRack.h"
#include "core/player/HesitantHand.h"
#include "core/player/voice/Articulators.h"
#include "models/midi/HandControls.hpp"
#include "models/bodies/ExcitationContext.hpp"
#include "models/modules/Model.hpp"
#include "models/strings/MeendGesture.hpp"
#include "models/sequencer/StepTouch.hpp"
#include "models/mix/StereoOutput.hpp"

namespace instrument
{
	// One voice: the four sympathetically coupled bodies, each with its exciter and its LFO.
	// Modulation runs at control rate (every LFO_CONTROL_INTERVAL_SAMPLES samples).
	class ModularVoice
	{
	public:
		ModularVoice();
		// Immediately clears every resonator, exciter and modulation state in this voice.
		void reset();

		// Where the instruments that a note does not play answer it: in its own voice, in the one voice they share, or this is that one.
		enum class Answers { Here, Elsewhere, Shared };
		void answer(Answers where, AnsweringBodies &bodiesOfAll)
		{
			answers = where;
			others = where == Answers::Here ? nullptr : &bodiesOfAll;
		}
		// Shared: one sample of what the notes do to its bodies. First how they stand, then, once the notes have pushed them, who has to wake.
		void showBodies();
		unsigned hearCalls(const Model &model, double sampleRate); // one bit for each that wakes
		// The last key of an instrument: it answers at that pitch once it is at rest.
		void rememberKey(int module, int key) { answerKey[module] = key; }
		int keyOf(int module) const { return soundingKey[module] + keyShift[module]; }
		// Plays `note` on every module (each with its own exciter).
		void start(const Model &model, int note, double velocity, double sampleRate, unsigned routed = 0, unsigned struck = ~0u, unsigned asked = 0);
		// Reuse the same solved bodies, modal displacements and oscillator phases.
		// Modules out of `struck` only answer by sympathy; those `asked` sound whatever keys they are given to.
		void restrike(const Model &model, double velocity, unsigned routed = 0, unsigned struck = ~0u, unsigned asked = 0);
		void ask(int i, bool asked) { audition[i] = asked; }
		// The stroke of a lifted key: no key will release it.
		// Where and how hard the stroke that has not sounded yet lands.
		void landAs(int i, const StepTouch &touch)
		{
			setTouch(i, touch);
			bodyStale[i] = true;
		}
		void holdStroke(int i) { strokeHold[i] = touch::RELEASE_STROKE_SECONDS; }
		int assignedKey(int i) const { return keyboardKey[i]; }
		bool onCurrentFret(int i, int key) const { return fretKeys[i][key - MIDI_NOTE_MIN]; }
		bool inAttackChord(int i, int key) const { return chordKeys[i][key - MIDI_NOTE_MIN]; }
		void releaseChordKey(int i, int key);
		bool keyHeld(int i) const { return moduleHeld[i] && !latched[i]; }
		bool preparePull(int i, int key, double velocity, const Model &model);
		void playKey(int i, int key, double velocity, const Model &model, bool connect);
		void liftKey(int i, bool pedal);
		void raise(int i, int key, double velocity, const Model &model); // whoever says words goes there without beginning again
		void liftPedal(unsigned modules);
		// Sets up silent bodies, ready for triggerModule (the sequencer's voice).
		void arm(const Model &model, double sampleRate, bool automatic = false);
		// Fades the voice out within VOICE_STEAL_FADE_SECONDS (stolen by a new note).
		void fadeOut(double sampleRate);
		bool isFading() const { return fadeStep > 0.0; }
		int work() const; // what it asks of the processor, in modes a sample
		int speakers() const; // how many of its modules say words
		// Which of two notes gives way when there is no time for both: a key that is held stays, then what is heard most.
		bool givesWayTo(const ModularVoice &other) const { return keyDown != other.keyDown ? !keyDown : loudness() < other.loudness(); }
		// Whether one of these modules (one bit each) still sounds the note of the voice.
		bool sounds(unsigned modules) const;
		// Plays `noteNum` on one module only, keeping the other bodies ringing (sequencer tracks).
		void triggerModule(int moduleIdx, int noteNum, double velocity, const Model &model, double sampleRate, const StepTouch &touch = {});
		// The held note of one module slides to `noteNum` (SLIDE_TIME_CONSTANT_SECONDS, or the fingers of a flute), its exciter keeps driving it
		// and its body follows the network's note map on the way. Returns false when the module holds no note.
		bool glideModule(const Model &m, int moduleIdx, int noteNum, const StepTouch &touch = {}, double velocity = -1.0); // negative: as hard as the note it leaves
		// What the latest note of that module says, for whoever sings words; `lead`: see Utterance.
		void say(int moduleIdx, const Syllable &words, double lead = Utterance::AT_ONCE);
		const Speaker *speaker(int moduleIdx) const { return active ? exciters[moduleIdx].speaker() : nullptr; }
		void leapRegister(int i, const Model &m); // of a pipe, towards the note it glides to
		void releaseModule(int moduleIdx);
		void release();
		void sustainRelease();
		void applyPedal(const PedalLifts &lifts);
		void follow(const GestureSource *source) { gestureSource = source; }
		void followTouch(FeelMotion *target) { motion = target; }
		// Its next note was written for a track: no key is given to it, and the octave of the keyboard does not move it.
		void readWritten(bool isWritten) { written = isWritten; }
		// Whether its string leans on the bridge of the module. `answering`: also when it only moves by sympathy. An instrument that answers
		// always leans on its bridge, so that its open and sympathetic strings answer with it.
		// What is left of a string on the bridge, 1 to 0: a key that comes up, or a sound that fades, takes it away in a few
		// milliseconds, or its push would stop at once. Once per sample.
		double grip(int module, double lift, bool answering);
		// `turned`, one bit for each module whose body becomes another: the one that sounds fades first (BODY_TURN_SECONDS).
		void updateLiveParams(const Model &model, double sampleRate, unsigned turned = 0);
		// Fades one module out and lets its key go: the instrument that played it is gone.
		void dropModule(int moduleIdx);
		StereoOutput tick(const Model &model, double transportPpq = 0.0, double bpm = 120.0, double barQuarters = 4.0, double barOrigin = 0.0, bool playing = true);

		ResonatorBank &body(int module) { return bodies[module]; }
		bool isActive() const { return active; }
		bool holdsModule(int moduleIdx) const { return active && moduleHeld[moduleIdx] && !isFading(); }
		int getNote() const { return note; }
		bool isKeyDown() const { return keyDown; }
		bool isSustainedByPedal() const { return pedalSustained; }
		// What the hand of each module does beside the keys. A sitar and a guzheng only pull up, by their own law.
		HandControls &hand(int module) { return hands[static_cast<std::size_t>(module)]; }
		void applyWheels(const Hands &all)
		{
			for (std::size_t i = 0; i < hands.size(); ++i)
				hands[i].wheel = all[i].wheel;
		}
		double getMeend(int module = 0) const { return std::max(0.0, hands[static_cast<std::size_t>(module)].wheel); }
		double getAge() const { return age; }
		// What a module radiates (before its pan), and its panned output.
		double getModuleOutput(int moduleIdx) const { return modOut[moduleIdx]; }
		double getModuleOutputLeft(int moduleIdx) const { return modOutL[moduleIdx]; }
		double getModuleOutputRight(int moduleIdx) const { return modOutR[moduleIdx]; }
		// True once after a module of this voice diverged and was silenced (the engine clears what it fed).
		bool takeDivergence();
		// The frequency the module plays now (on its way, while it glides).
		double getModuleFrequency(int moduleIdx) const { return moduleF0[moduleIdx]; }
		// The strokes a drum has received since the last call, one bit per key of the octave.
		void playedBy(int module, Musician &who) { exciters[module].playedBy(who); }
		unsigned takeStrokes(int module) { return std::exchange(struckKeys[module], 0u); }
		unsigned takeAttacks(int module) { return std::exchange(attacks[module], 0u); } // how many since the last call
		// Adds what each of its bodies sounds. `string`: the one a tanpura that plays by itself has under its finger.
		void shine(SoundLight &light, const Model &model, int string = -1) const;
		const MouthGesture *mouth(int module) const; // of whoever sounds there by the mouth, none otherwise
		double getModuleNote(int moduleIdx) const { return (moduleKeyboardPosition[moduleIdx] + 1.0) * 0.5 * MIDI_NOTE_NUMBER_MAX; }

	private:
		LidFilter lid[NUM_MODULES];
		void setTiming(double sampleRate);
		ExcitationContext excitation(int moduleIdx, const BodyModuleParams &params) const;
		void updateModulation(const Model &model, double transportPpq, double bpm, double barQuarters, double barOrigin);
		BodyModuleParams moduleParams(int moduleIdx, const Model &model) const;
		bool applyLfoModulation(int moduleIdx, int target, BodyModuleParams &modParams, double lfoVal);
		bool advanceGlide(int moduleIdx);
		bool pullToKey(int i, int key, const Model &model);
		bool fingerToKey(int i, int key, double velocity, const Model &model);
		const MeendLaw &pullLaw(int i, double base, const Model &model) const;
		void shineString(StringsLight &light, int i, const Model &model, double power, int string) const;
		void refreshKeys();
		void landKnobs(int moduleIdx, const Model &model); // for a new stroke
		void rebuildBody(int moduleIdx, const Model &model);
		void restoreBody(int moduleIdx, const Model &model);
		void setTouch(int moduleIdx, const StepTouch &touch);
		double keyDamping(int moduleIdx, const Model &model) const;
		void beginAttack(int moduleIdx, const Model &model);
		void silenceModule(int moduleIdx);
		// Advances the fade of dropped and turning modules, and puts to sleep those that have died away.
		void retireModules();
		// A body at rest that nothing can set ringing costs nothing until its next attack.
		bool asleep(int moduleIdx) const { return !awake[moduleIdx] && !roused[moduleIdx] && !(answers == Answers::Here && sympathy.reaches(moduleIdx)); }
		void rouse(int moduleIdx, const Model &model);
		bool anyExciterActive() const;
		bool anyModuleHeld() const;

		bool active = false;
		bool diverged = false;
		bool keyDown = false;
		bool pedalSustained = false;
		Hands hands{}, handsNow{}; // where they are, and where the sound has followed them
		double vibratoPhase = 0.0;
		double strokeHold[NUM_MODULES]{}; // seconds before a stroke of a lifted key is released
		bool pedalDown[NUM_MODULES]{};
		void moveWheels(double elapsed, const Model &model);
		double bendOf(int moduleIdx, const BodyModuleParams &params) const;
		int keyboardKey[NUM_MODULES]{};
		double drawnPitch[NUM_MODULES]{}, wavePitch[NUM_MODULES]{};
		bool latched[NUM_MODULES]{};
		double keyPull[NUM_MODULES]{}, keyboardClock = 0.0;
		MeendGesture gestures[NUM_MODULES]{};
		std::bitset<MIDI_KEY_COUNT> fretKeys[NUM_MODULES];
		std::bitset<MIDI_KEY_COUNT> chordKeys[NUM_MODULES];
		double chordDeadline[NUM_MODULES]{};
		int openKey[NUM_MODULES]{};
		double openLength[NUM_MODULES]{}; // m, of the string that key left open
		double fingerPosition[NUM_MODULES]{};
		bool moduleHeld[NUM_MODULES] = {false, false, false, false};
		bool moduleHasNote[NUM_MODULES] = {false, false, false, false};
		bool roused[NUM_MODULES] = {}; // set ringing by the thread of another one: it goes on when that is cut
		bool awake[NUM_MODULES] = {};
		bool broken[NUM_MODULES] = {}; // it diverged: nothing more of it until its next stroke
		double moduleSilence[NUM_MODULES] = {};
		double moduleGain[NUM_MODULES] = {1.0, 1.0, 1.0, 1.0};
		bool dropped[NUM_MODULES] = {};
		double leaning[NUM_MODULES] = {1.0, 1.0, 1.0, 1.0}; // on the bridge, but for what fades
		bool turning[NUM_MODULES] = {}; // its body fades, another waits
		bool atRest[NUM_MODULES] = {};	// the one that waits has nothing of its motion to take: only a string becomes a string
		void stillBody(int moduleIdx);
		bool leaves(int i) const { return dropped[i] || turning[i]; } // it sounds as it was, whatever the model says
		double fadeGain = 1.0;
		double fadeStep = 0.0;
		int note = -1;
		bool autoSource = false;
		const GestureSource *gestureSource = nullptr;
		FeelMotion *motion = nullptr;
		std::array<double, NUM_MODULES> forceOffset{}, contactOffset{};
		bool audition[NUM_MODULES] = {}; // sounding because the window asked, not from a key it is given to
		bool routedFrom(int i, const BodyModuleParams &params) const
		{
			if (answers == Answers::Shared)
				return true;
			return autoSource ? params.autoTanpura : written || note < 0 ? params.sequencerEnabled : params.keyboardEnabled || audition[i];
		}
		double age = 0.0;
		double heard = 0.0, heardKeep = 0.0; // how loud it has just been, and what is left of it after a sample
		double loudness() const { return age < SILENCE_MIN_AGE_SECONDS ? std::numeric_limits<double>::infinity() : heard; } // a stroke has not been heard yet
		double silenceTime = 0.0;
		double sampleRate = 48000.0;
		double dt = 1.0 / 48000.0;
		double glideKeep = 0.0; // share of a glide's remaining interval left after one control interval
		double velocity = 1.0;
		int controlCountdown = 0;

		ResonatorBank bodies[NUM_MODULES];
		Bell bells[NUM_MODULES]; // of the bores that lips blow into
		GluedFilm film[NUM_MODULES];
		HeadRadiation headAir[NUM_MODULES];
		SympatheticCoupling sympathy;
		Answers answers = Answers::Here;
		AnsweringBodies *others = nullptr;
		AnsweringThreads threads;
		int answerKey[NUM_MODULES] = {ANSWER_KEY, ANSWER_KEY, ANSWER_KEY, ANSWER_KEY};
		SnareBed snareBeds[NUM_MODULES];
		StrokeScale strokeScales[NUM_MODULES];
		double bodyHeard(int i, int geom);
		ExciterRack exciters[NUM_MODULES];
		OrganNetwork organs; // where the movements of their mouths are worked out, one after the other
		Syllable said[NUM_MODULES];
		double saidLead[NUM_MODULES] = {};
		double throughAir[NUM_MODULES] = {}; // 0 to 1, how much of what is heard is the air of a mouth that says words
		Articulators mouths[NUM_MODULES];
		// The note a module plays, bends and tuning included (Hz).
		double playedNote(int module, const BodyModuleParams &params) const;
		double bodyNote(int module, const BodyModuleParams &params) const; // of the body itself, before any tuning: a pipe without holes keeps its own
		// Gives the module the mouth it plays with, moved by `seconds`, at once for a new player. True once it has moved.
		bool holdMouth(int module, BodyModuleParams &params, double seconds);
		GesturePlayer moving; // the gestures of every module: one may move the knobs of another
		double moduleF0[NUM_MODULES] = {440.0, 440.0, 440.0, 440.0};
		int keyShift[NUM_MODULES] = {}; // semitones from the key of a module to its note
		bool written = false;
		int shiftOf(const BodyModuleParams &params) const { return written ? 0 : params.keyShift; }
		double keyFrequency(int moduleIdx, int key) const { return temperaments[moduleIdx].frequency(key + keyShift[moduleIdx]); }
		Temperament temperaments[NUM_MODULES];
		int soundingKey[NUM_MODULES] = {}; // the key moduleF0 comes from
		// Sounding notes follow the scale when it changes.
		void retune(const Model &model);
		double glideTargetF0[NUM_MODULES] = {440.0, 440.0, 440.0, 440.0};
		bool gliding[NUM_MODULES] = {false, false, false, false};
		FingerSlide fingers[NUM_MODULES]; // of a flute, which does not glide as the others
		void takeBreath(int i);
		void readBreath(int i, const Model &m);
		double scoredBreath[NUM_MODULES] = {-1.0, -1.0, -1.0, -1.0}; // of the roll, negative when it says nothing
		bool musicPlays = true;
		double feltBy(int i, double struck, const Model &m) const;
		bool breathes(int i, const BodyModuleParams &p) const;
		double playedVelocity(int i, const BodyModuleParams &p) const;
		HandControls hesitantBreath(int i) const;
		void hesitate(int i, const Model &m, const BodyModuleParams &p, double ppq, double elapsed);
		HesitantHand players[NUM_MODULES]; // how sure of itself each plays
		std::uint64_t strokesPlayed = 0;
		double moduleVelocity[NUM_MODULES] = {1.0, 1.0, 1.0, 1.0};
		unsigned bellCollisions[NUM_MODULES] = {};
		bool aside[NUM_MODULES] = {};		  // this voice plays nothing on it: no body there
		int strokeKey[NUM_MODULES] = {};	  // what a drum's hand plays
		DrumStroke strokes[NUM_MODULES];	  // and how it did: a pad that is given another one plays it the next time
		unsigned struckKeys[NUM_MODULES] = {}, attacks[NUM_MODULES] = {};
		double strokeTime[NUM_MODULES] = {}; // seconds since that stroke
		bool handRests[NUM_MODULES] = {};
		double moduleStrikeZone[NUM_MODULES] = {SEQ_ARTICULATION_INHERIT, SEQ_ARTICULATION_INHERIT,
			SEQ_ARTICULATION_INHERIT, SEQ_ARTICULATION_INHERIT};
		double moduleHardnessAmount[NUM_MODULES] = {SEQ_ARTICULATION_INHERIT, SEQ_ARTICULATION_INHERIT,
			SEQ_ARTICULATION_INHERIT, SEQ_ARTICULATION_INHERIT};
		StepTouch moduleTouch[NUM_MODULES]; // the curves of the sequencer's step
		double moduleDamper[NUM_MODULES] = {0.0, 0.0, 0.0, 0.0};
		double moduleKeyboardPosition[NUM_MODULES] = {0.0, 0.0, 0.0, 0.0};

		bool pendingAttack[NUM_MODULES] = {};
		double panOffset[NUM_MODULES] = {0.0, 0.0, 0.0, 0.0};
		double panLeft[NUM_MODULES] = {}, panRight[NUM_MODULES] = {};
		GlidingValue heardLeft[NUM_MODULES], heardRight[NUM_MODULES]; // the same, on their way
		bool placed[NUM_MODULES] = {};
		KnobGlide knobs[NUM_MODULES];
		PullGlide pulls[NUM_MODULES];
		double reedFreed[NUM_MODULES] = {}; // by the lips, as its pipe was last cut (BodyModuleParams::lipsFreed)
		bool bodyStale[NUM_MODULES] = {false, false, false, false}; // set up for an LFO, or for a note it glided away from

		double modOut[NUM_MODULES] = {0.0, 0.0, 0.0, 0.0};
		double modOutL[NUM_MODULES] = {0.0, 0.0, 0.0, 0.0};
		double modOutR[NUM_MODULES] = {0.0, 0.0, 0.0, 0.0};
	};
}
