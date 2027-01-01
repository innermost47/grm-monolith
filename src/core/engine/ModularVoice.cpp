// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/engine/ModularVoice.h"
#include "core/feel/FeelConstants.hpp"
#include "core/feel/SerpentConstants.hpp"
#include "core/drums/HandConstants.hpp"
#include "core/exciters/ContactModel.h"
#include <algorithm>
#include <cmath>
#include "core/mix/PanLaw.h"
#include "core/player/HesitationConstants.hpp"
#include "core/player/MouthAnatomy.hpp"
#include "core/gestures/StepCurves.h"
#include "core/drums/JingleCluster.h"
#include "core/drums/Drums.h"
#include "core/winds/FluteConstants.hpp"
#include "core/winds/Flutes.h"
#include "core/winds/Reeds.h"
#include "core/winds/BreathHand.h"
#include "core/winds/BreathHandConstants.hpp"
#include "core/winds/LipWheels.hpp"
#include "core/winds/Lips.h"
#include "core/winds/SungBreath.h"
#include "core/drums/ShakeConstants.hpp"
#include "core/midi/TouchConstants.hpp"
#include "core/piano/DamperConstants.hpp"
#include "core/midi/WheelConstants.hpp"
#include "core/drums/DrumConstants.hpp"
#include "core/gestures/GestureTargets.h"
#include "core/mix/MixerConstants.hpp"
#include "core/tuning/Tuning.h"
#include "core/strings/Meend.h"
#include "core/strings/MeendConstants.hpp"
#include "core/strings/StringSetSolver.h"
#include "core/bodies/topologies/VocalTractTopology.h"
#include "core/strings/StringSetConstants.hpp"
#include "core/bodies/NoteScaling.h"
#include "models/gestures/LfoTarget.hpp"

namespace instrument
{
	namespace
	{
		double scaled(double value, double lfoVal, double min, double max)
		{
			return std::clamp(value * (1.0 + lfoVal * LFO_RATIO_DEPTH), min, max);
		}

		double shifted(double value, double lfoVal, double depth, double min, double max)
		{
			return std::clamp(value + lfoVal * depth, min, max);
		}

		double keyboardPosition(double midiNote)
		{
			return 2.0 * std::clamp(midiNote / MIDI_NOTE_NUMBER_MAX, 0.0, 1.0) - 1.0;
		}

		// The pitch of `hz` once the module moves it by its semitones.
		double transposed(double hz, const BodyModuleParams &p) { return hz * std::exp2(p.pitchOffset / SEMITONES_PER_OCTAVE); }

		// The module's snare unit, switched off under bodies that do not drive one.
		SnareParams snareUnit(const BodyModuleParams &p)
		{
			SnareParams unit = p.snare;
			if (!drivesSnareUnit(p.geom))
				unit.strainer = 0.0;
			return unit;
		}
	}

	void ModularVoice::reset()
	{
		motion = nullptr;
		forceOffset.fill(0.0);
		contactOffset.fill(0.0);
		active = diverged = keyDown = pedalSustained = false;
		fadeGain = 1.0;
		fadeStep = 0.0;
		note = -1;
		age = silenceTime = 0.0;
		glideKeep = velocity = 0.0;
		controlCountdown = 0;
		moving.reset();
		threads.reset();

		for (int i = 0; i < NUM_MODULES; ++i)
		{
			moduleHeld[i] = awake[i] = roused[i] = dropped[i] = turning[i] = audition[i] = broken[i] = false;
			moduleSilence[i] = throughAir[i] = 0.0;
			moduleGain[i] = 1.0;
			moduleHasNote[i] = false;
			moduleF0[i] = glideTargetF0[i] = 440.0;
			gliding[i] = false;
			moduleVelocity[i] = moduleDamper[i] = 0.0;
			moduleStrikeZone[i] = moduleHardnessAmount[i] = SEQ_ARTICULATION_INHERIT;
			moduleKeyboardPosition[i] = 0.0;
			pendingAttack[i] = false;
			panOffset[i] = 0.0;
			lid[i].reset();
			bodyStale[i] = false;
			modOut[i] = modOutL[i] = modOutR[i] = 0.0;
			bodies[i].reset();
			bells[i].reset();
			film[i].reset();
			headAir[i].reset();
			exciters[i].stop();
			snareBeds[i].reset();
			strokeScales[i].reset();
		}
	}

	ModularVoice::ModularVoice()
	{
		for (auto &exciter : exciters)
			exciter.thinkWith(organs);
	}

	void ModularVoice::setTiming(double sr)
	{
		sampleRate = sr;
		dt = 1.0 / sr;
		glideKeep = std::exp(-LFO_CONTROL_INTERVAL_SAMPLES * dt / SLIDE_TIME_CONSTANT_SECONDS);
		heardKeep = std::exp(-dt / VOICE_HEARD_SECONDS);
	}

	int ModularVoice::work() const
	{
		int modes = VOICE_OVERHEAD + SPEAKER_WORK * speakers();
		for (int i = 0; i < NUM_MODULES; ++i)
			if (!asleep(i))
				modes += bodies[i].getModeCount() * bodies[i].getSteps();
		return modes;
	}

	int ModularVoice::speakers() const
	{
		int count = 0;
		for (int i = 0; i < NUM_MODULES; ++i)
			count += speaker(i) != nullptr ? 1 : 0;
		return count;
	}

	bool ModularVoice::sounds(unsigned modules) const
	{
		for (int i = 0; i < NUM_MODULES; ++i)
			if ((modules >> i & 1u) != 0 && awake[i] && moduleHasNote[i] && !dropped[i])
				return true;
		return false;
	}

	double ModularVoice::bodyNote(int i, const BodyModuleParams &p) const { return Flutes::natural(p) ? Flutes::ownNote(p) : moduleF0[i]; }

	double ModularVoice::playedNote(int i, const BodyModuleParams &p) const
	{
		const double hz = Flutes::natural(p) ? Flutes::harmonic(p, moduleF0[i]) * Flutes::ownNote(p) : moduleF0[i];
		return hz * std::pow(2.0, (p.pitchOffset + p.bend) / SEMITONES_PER_OCTAVE);
	}

	bool ModularVoice::holdMouth(int i, BodyModuleParams &p, double seconds)
	{
		if (!p.usesMouth())
			return false;
		Lips::shape(p, handsNow[static_cast<std::size_t>(i)]);
		if (exciters[i].sniffing())
		{
			if (p.pressesMouth())
			{
				p.mouth.tongue = anatomy::SHUTTING_TONGUE;
				p.mouth.height = anatomy::SHUTTING_HEIGHT;
			}
			else
			{
				p.mouth.jaw = p.mouth.lips = 0.0;
				p.mouth.velum = 1.0;
			}
		}
		if (p.pressesMouth() && p.lips.toot)
			p.mouth.height = std::min(p.mouth.height, anatomy::TOOTING_HEIGHT);
		const unsigned before = mouths[i].moves();
		const bool sounding = exciters[i].isActive() || awake[i];
		const int asked = p.singer, singing = exciters[i].singer();
		if (singing >= 0)
			p.singer = singing; // they keep their mouth to the end of their breath
		p.airway = sounding ? &mouths[i].move(p, playedNote(i, p), seconds) : &mouths[i].place(p, playedNote(i, p));
		p.singer = asked;
		return mouths[i].moves() != before;
	}

	void ModularVoice::say(int i, const Syllable &words, double lead)
	{
		said[i] = words;
		saidLead[i] = lead;
		if (!pendingAttack[i])
			exciters[i].utter(words, lead);
	}

	const MouthGesture *ModularVoice::mouth(int i) const
	{
		if (const auto *who = speaker(i))
			return &who->stands();
		return active && exciters[i].isActive() && mouths[i].air() != nullptr ? &mouths[i].stands() : nullptr;
	}

	// Whoever blows or sings hesitates with their breath, whoever bows or shakes with their arm, whoever strikes with each stroke.
	bool ModularVoice::breathes(int i, const BodyModuleParams &p) const
	{
		return p.exciter == ExciterLips || SungBreath::is(p) || Reeds::is(p) || Flutes::is(p);
	}

	double ModularVoice::playedVelocity(int i, const BodyModuleParams &p) const
	{
		if (breathes(i, p))
			return moduleVelocity[i];
		return std::min(1.0, moduleVelocity[i] * (drivesHeldNote(p.exciter) ? players[i].held() : players[i].struck()));
	}

	// As a breath controller that trembles: under its middle it holds the breath back, over it, it pushes.
	HandControls ModularVoice::hesitantBreath(int i) const
	{
		auto hand = handsNow[static_cast<std::size_t>(i)];
		const double share = players[i].held();
		if (share == 1.0)
			return hand;
		const double asked = hand.blown < 0.0 ? breathhand::ASKED : hand.blown;
		hand.blown = std::clamp(asked * (share < 1.0 ? share : 1.0 + hesitation::FIRMER * (share - 1.0)), 0.0, 1.0);
		return hand;
	}

	void ModularVoice::hesitate(int i, const Model &m, const BodyModuleParams &p, double ppq, double elapsed)
	{
		const double amount = autoSource ? 0.0 : m.modules[i].hesitation; // a tanpura that plays by itself has all its life to get it right
		const auto &hand = handsNow[static_cast<std::size_t>(i)];
		HandControls firm = hand;
		if (!BreathHand::byWheel(p))
			firm.vibrato = 0.0;
		if (!breathes(i, p))
			firm = {}; // a breath says nothing to an arm
		const double meant = std::max(BreathHand::pushed(firm, moduleVelocity[i]) * BreathHand::let(firm), hand.pressure);
		if (!pendingAttack[i])
			return players[i].hold(meant, amount, elapsed);
		players[i].strike(meant, amount, HesitantHand::occasion(soundingKey[i], i, musicPlays ? ppq : -1.0, ++strokesPlayed));
	}

	ExcitationContext ModularVoice::excitation(int i, const BodyModuleParams &p) const
	{
		const auto hand = breathes(i, p) && !Reeds::is(p) ? hesitantBreath(i) : handsNow[static_cast<std::size_t>(i)];
		const double strength = playedVelocity(i, p);
		ExcitationContext c;
		c.sampleRate = sampleRate;
		// A pre-pulled string already has its bent frequency when the mizrab contacts it.
		c.frequency = p.meend > 0.0 && bodies[i].playedFrequency() > 0.0 ? bodies[i].playedFrequency()
			: playedNote(i, p);
		c.velocity = strength;
		c.sureness = players[i].held();
		c.vocal = p.vocal;
		if (p.vocal.wheelStirs)
			c.vocal.feeling += (1.0 - c.vocal.feeling) * handsNow[static_cast<std::size_t>(i)].vibrato;
		c.breathing = p.breathing;
		c.singer = p.singer;
		c.drivenByFlow = VocalTractTopology::sung(p);
		if (p.exciter == ExciterVoice && p.vocal.style != vocal::Legacy)
		{
			c.mouth = VocalTractTopology::airway(p, c.frequency);
			c.velum = mouths[i].opening();
			if (p.vocal.style == vocal::Words)
			{
				c.organs = p.geom == GEOM_VOCAL_TRACT ? p.mouth : anatomy::VOWEL_GESTURES[anatomy::VowelE];
				c.tractLength = p.geom == GEOM_VOCAL_TRACT ? p.size / vocal::TRACT_LENGTHS[p.singer] : 1.0;
				c.words = said[i];
				c.wordsLead = saidLead[i];
			}
		}
		if (const auto *set = bodies[i].hasBells() ? JingleCluster::of(p.jingles) : nullptr)
		{
			c.grainContact = set->contact;
			c.struckGrains = set->struck;
		}
		c.flute = Flutes::is(p);
		if (c.flute)
		{
			c.jet = p.jet;
			c.blow = p.blow;
			c.push = Flutes::push(p, hand, strength);
			c.calmed = Flutes::calmed(p, hand, strength);
			c.opening = Flutes::opening(p, hand, strength);
		}
		c.cane = Reeds::is(p);
		if (c.cane)
		{
			c.blow = p.blow;
			c.reed = Reeds::held(p, c.frequency, Reeds::bite(p, hand));
			c.reed.opening *= Reeds::room(p.lipsFreed);
		}
		c.breath = std::clamp(p.shape, PARAM_UNIT_MIN, PARAM_UNIT_MAX);
		c.pick = p.pick;
		c.force = std::clamp(p.force, PARAM_FORCE_MIN, PARAM_FORCE_MAX) * p.stroke.force;
		if (drivesHeldNote(p.exciter))
			c.force *= 1.0 + touch::PRESSURE_FORCE * hand.pressure;
		c.swing = p.exciter == ExciterStrike ? p.stroke.swing : 1.0;
		c.gain = p.stroke.gain;
		const double normalizedVelocity = std::clamp(strength, 0.0, 1.0);
		const double hardnessMaximum = std::clamp(p.hardness + p.stroke.hardness - drums::NEUTRAL, PARAM_UNIT_MIN, PARAM_UNIT_MAX);
		const double hardnessAmount = moduleHardnessAmount[i] >= 0.0 ? std::clamp(moduleHardnessAmount[i], 0.0, 1.0)
			: std::pow(std::min(normalizedVelocity * c.swing, 1.0), MIDI_VELOCITY_HARDNESS_CURVE);
		const double stepHardness = p.exciter == ExciterStrike ? ContactModel::struckHardness(hardnessMaximum, hardnessAmount)
			: hardnessMaximum * hardnessAmount;
		c.hardness = moduleHardnessAmount[i] >= 0.0 && bodies[i].hammerSpec().mass > 0.0 ? hardnessMaximum : stepHardness;
		if (p.exciter == ExciterLips)
		{
			c.lips = p.lips;
			c.lipSpread = p.mouth.lips;
			c.bore = isAirColumn(p.geom) ? bodies[i].bore() : 0.0;
			c.mouth = p.pressesMouth() && p.airway != nullptr ? *p.airway : AirwayModes{};
			c.lipFrequency = p.geom == GEOM_VOCAL_TRACT ? c.frequency * (p.lips.toot ? 2.0 : 1.0)
				: bodies[i].lipResonance(p.lips.toot, c.frequency);
			c.lipPull = std::exp2(p.lipPull() / SEMITONES_PER_OCTAVE);
			c.lipTension = Lips::tension(p, hand);
			c.lipBreath = BreathHand::let(hand);
		}
		c.hammer = bodies[i].hammerSpec();
		c.pianoAmount = c.hammer.mass > 0.0 ? (p.felt ? 1.0 : p.shape) : 0.0;
		if (const double speed = Drums::handSpeed(p, normalizedVelocity); speed > 0.0)
		{
			// A faster hand meets stiffer flesh by itself: velocity does not touch its firmness.
			c.hammer = Drums::hand(p, moduleHardnessAmount[i] >= 0.0 ? stepHardness : hardnessMaximum);
			c.handGrain = hand::GRAIN;
			c.handSpeed = speed;
			c.handLevel = Drums::handLevel(p);
			c.handRest = Drums::handRest(p);
		}
		c.strings = bodies[i].getCourseSize();
		c.modalMass = std::max(bodies[i].getMass(), 1e-12);
		c.damping = bodies[i].getLowestDamping();
		if (Flutes::natural(p))
		{
			c.harmonic = Flutes::harmonic(p, moduleF0[i]);
			c.damping *= std::sqrt(static_cast<double>(c.harmonic)); // it loses more than the note of the whole pipe, as the root of its frequency
		}
		c.coupling = bodies[i].getLowestDriveCoupling();
		if (c.cane)
		{
			c.reedEffort = Reeds::effort(p, hand, c.effort(), strength);
			c.reedLoad = c.modalMass * (p.geom == GEOM_CONE ? 2.0 : 4.0) * c.frequency;
		}
		if (SungBreath::is(p))
		{
			c.sungEffort = SungBreath::effort(p, hand, c.effort(), strength);
			c.sungBreath = BreathHand::let(hand);
		}
		if (p.exciter == ExciterLips)
			c.lipEffort = Lips::effort(p, hand, c.effort(), strength);
		return c;
	}

	void ModularVoice::arm(const Model &m, double sr, bool automatic)
	{
		autoSource = automatic;
		note = -1;
		keyDown = false;
		pedalSustained = false;
		keyboardClock = 0.0;
		std::fill(std::begin(pedalDown), std::end(pedalDown), false);
		std::fill(std::begin(strokeHold), std::end(strokeHold), 0.0);
		handsNow = hands; // a new note starts with the wheel where it is
		vibratoPhase = 0.0;
		age = 0.0;
		silenceTime = 0.0;
		active = true;
		setTiming(sr);
		velocity = 0.0;
		controlCountdown = 0;
		fadeGain = 1.0;
		fadeStep = 0.0;
		moving.reset();
		threads.reset();

		for (int i = 0; i < NUM_MODULES; ++i)
		{
			keyboardKey[i] = -1;
			latched[i] = aside[i] = false;
			keyPull[i] = 0.0;
			gestures[i] = {};
			chordKeys[i].reset();
			chordDeadline[i] = 0.0;
			openKey[i] = -1;
			fingerPosition[i] = 0.0;
			moduleVelocity[i] = 0.0;
			setTouch(i, {});
			moduleHasNote[i] = false;
			moduleKeyboardPosition[i] = 0.0;
			knobs[i].land(m.modules[i]);
			film[i].land(m.modules[i].jet.membraneAt);
			pulls[i].rest();
			reedFreed[i] = Reeds::freed(m.modules[i], handsNow[static_cast<std::size_t>(i)]);
			BodyModuleParams params = m.modules[i];
			params.lipsFreed = reedFreed[i];
			holdMouth(i, params, 0.0);
			bodies[i].setup(params, bodyNote(i, params), sr, false, &m.noteMaps[i]);
			exciters[i].stop();
			pendingAttack[i] = false;
			panOffset[i] = 0.0;
			lid[i].reset();
			bodyStale[i] = placed[i] = false;
			moduleHeld[i] = awake[i] = roused[i] = dropped[i] = turning[i] = broken[i] = false;
			moduleSilence[i] = 0.0;
			moduleGain[i] = 1.0;
			gliding[i] = false;
			bodies[i].setExtraDamping(0.0, dt);
			if (drivesSnareUnit(m.modules[i].geom))
				snareBeds[i].configure(snareUnit(m.modules[i]), sr);
			snareBeds[i].reset();
			strokeScales[i].reset();
		}
	}

	void ModularVoice::start(const Model &m, int n, double vel, double sr, unsigned routed, unsigned struck, unsigned asked)
	{
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			temperaments[i] = m.temperaments[i];
			keyShift[i] = shiftOf(m.modules[i]);
			moduleF0[i] = keyFrequency(i, n);
			soundingKey[i] = n;
		}
		arm(m, sr);
		note = n;
		restrike(m, vel, routed, struck, asked);
	}

	void ModularVoice::restrike(const Model &m, double vel, unsigned routed, unsigned struck, unsigned asked)
	{
		age = silenceTime = 0.0;
		pedalSustained = false;
		keyDown = true;
		velocity = vel;
		retune(m);

		for (int i = 0; i < NUM_MODULES; ++i)
		{
			if (awake[i] && (struck & (1u << i)) == 0)
				continue; // it sounds a note of its own, which this stroke is not for
			aside[i] = (routed & (1u << i)) != 0 || !Drums::answers(m.modules[i], note);
			if (aside[i])
			{
				silenceModule(i);
				continue;
			}
			ask(i, (asked >> i & 1u) != 0);
			moduleVelocity[i] = feltBy(i, vel, m);
			moduleHasNote[i] = true;
			readBreath(i, m);
			strokeKey[i] = note;
			strokes[i] = Drums::stroke(m.modules[i], note);
			setTouch(i, {});
			landKnobs(i, m);
			if (const int shift = shiftOf(m.modules[i]); keyShift[i] != shift)
			{
				keyShift[i] = shift;
				moduleF0[i] = keyFrequency(i, note);
				bodyStale[i] = true;
			}
			moduleKeyboardPosition[i] = keyboardPosition(note);
			if ((written || audition[i] || m.modules[i].hearsKey(note)) && (struck & (1u << i))) // the others only answer by sympathy
			{
				keyboardKey[i] = note;
				latched[i] = false;
				beginAttack(i, m);
			}
		}
	}

	const MeendLaw &ModularVoice::pullLaw(int i, double base, const Model &m) const
	{
		return m.noteMaps[i].meend[NoteScaling::wireNote(transposed(base, m.modules[i]))];
	}

	void ModularVoice::releaseChordKey(int i, int key)
	{
		if (key == openKey[i])
			openKey[i] = -1;
		if (inAttackChord(i, key))
		{
			chordKeys[i].reset(key - MIDI_NOTE_MIN);
			chordDeadline[i] = 0.0;
		}
	}

	bool ModularVoice::preparePull(int i, int key, double vel, const Model &m)
	{
		// The first note opens a fixed window. Later notes never extend it.
		if (openKey[i] >= 0 || !keyHeld(i) || keyboardClock >= chordDeadline[i] || onCurrentFret(i, key))
			return false;
		const int high = std::max(keyboardKey[i], key);
		const double base = std::min(moduleF0[i], keyFrequency(i, key));
		// A middle key is a landing point; leave the sounding pull untouched.
		const bool interior = high == keyboardKey[i] && base == moduleF0[i];
		const double pull = interior ? keyPull[i]
			: Meend::fractionForRatio(pullLaw(i, base, m), keyFrequency(i, high) / base);
		if (pull < 0.0)
			return false;

		chordKeys[i].set(key - MIDI_NOTE_MIN);
		fretKeys[i] = chordKeys[i];
		if (interior)
			return true;
		keyboardKey[i] = high;
		if (base < moduleF0[i])
			soundingKey[i] = key;
		moduleF0[i] = base;
		moduleKeyboardPosition[i] = keyboardPosition(Tuning::noteOf(base) - keyShift[i]);
		if (key == high && pendingAttack[i])
			moduleVelocity[i] = feltBy(i, vel, m);
		keyPull[i] = pull;
		gestures[i] = {pull, pull, keyboardClock, 0.0};
		rebuildBody(i, m);
		if (!pendingAttack[i] && exciters[i].pushingString())
			exciters[i].retunePluck(excitation(i, moduleParams(i, m)));
		return true;
	}

	bool ModularVoice::pullToKey(int i, int key, const Model &m)
	{
		const double target = keyFrequency(i, key);
		// Releasing tension can only descend as far as the original stop.
		const double base = moduleF0[i];
		if (target < base)
			return false;
		const auto &law = pullLaw(i, base, m);
		const double destination = Meend::fractionForRatio(law, target / base);
		if (destination < 0.0)
			return false;
		fretKeys[i].set(key - MIDI_NOTE_MIN);
		const double travel = (destination - keyPull[i]) * law.reach;
		auto &gesture = gestures[i];
		const double spacing = keyboardClock - gesture.onset;
		gesture = {keyPull[i], destination, keyboardClock, Meend::duration(m.noteMaps[i].timing, travel, spacing)};
		gliding[i] = false;
		return true;
	}

	bool ModularVoice::fingerToKey(int i, int key, double velocity, const Model &m)
	{
		if (openKey[i] < 0 || key < openKey[i] || key - openKey[i] > meend::PARDA_COUNT ||
			m.modules[i].exciter != ExciterPluck || pendingAttack[i])
			return false;
		const double target = keyFrequency(i, key);
		const bool hammer = target > moduleF0[i];
		const double length = key == openKey[i] ? openLength[i] : pullLaw(i, target, m).speaking;
		const auto &finger = m.noteMaps[i].finger;
		if (length <= finger.width || finger.release <= 0.0)
			return false;
		// Bridge at zero. On release the old fret lies inside the new speaking length.
		fingerPosition[i] = hammer ? 1.0 - finger.width / (2.0 * length)
			: pullLaw(i, moduleF0[i], m).speaking / length;
		const double priorVelocity = moduleVelocity[i];
		moduleVelocity[i] = velocity;
		moduleF0[i] = target;
		soundingKey[i] = key;
		moduleKeyboardPosition[i] = keyboardPosition(key);
		fretKeys[i].set(key - MIDI_NOTE_MIN);
		gestures[i] = {0.0, 0.0, keyboardClock, 0.0};
		keyPull[i] = 0.0;
		rebuildBody(i, m);
		auto contact = excitation(i, moduleParams(i, m));
		if (hammer)
			exciters[i].hammerOn(contact);
		else
		{
			contact.velocity = priorVelocity;
			exciters[i].noteOn(ExciterPluck, contact);
		}
		controlCountdown = 0;
		return true;
	}

	// The fingers of the artist, through the touch of this module. What is written, or asked by the window, is played as it stands.
	double ModularVoice::feltBy(int i, double struck, const Model &m) const { return written || audition[i] || note < 0 ? struck : m.modules[i].strengthOf(struck); }

	// A new stroke, or a new note in the same breath: from there, the wheel has everything to take over again.
	void ModularVoice::takeBreath(int i)
	{
		auto &hand = handsNow[static_cast<std::size_t>(i)];
		hand.swept = hand.vibrato;
	}

	// A stroke whose breath is written starts with it.
	void ModularVoice::readBreath(int i, const Model &m)
	{
		takeBreath(i);
		auto &hand = handsNow[static_cast<std::size_t>(i)];
		scoredBreath[i] = gestureSource != nullptr ? gestureSource->breathAt(i) : -1.0;
		if (scoredBreath[i] < 0.0)
			return;
		hand.blown = scoredBreath[i];
		if (BreathHand::byWheel(m.modules[i]))
			hand.vibrato = hand.swept = 0.0;
	}

	void ModularVoice::playKey(int i, int key, double vel, const Model &m, bool connect)
	{
		vel = feltBy(i, vel, m);
		chordDeadline[i] = 0.0;
		const bool slide = connect && keyHeld(i) && key != keyboardKey[i];
		keyboardKey[i] = key;
		latched[i] = false;
		if (!(slide && (courses::pulledLayout(m.noteMaps[i].stringSet) ?
			(fingerToKey(i, key, vel, m) || pullToKey(i, key, m)) : glideModule(m, i, key, {}, vel))))
		{
			keyPull[i] = 0.0;
			triggerModule(i, key, vel, m, sampleRate);
		}
		refreshKeys();
	}

	void ModularVoice::raise(int i, int key, double vel, const Model &m)
	{
		if (!keyHeld(i))
			return playKey(i, key, vel, m, false);
		if (key != keyboardKey[i])
			playKey(i, key, vel, m, true);
		if (vel > 0.0)
			moduleVelocity[i] = feltBy(i, vel, m);
	}

	void ModularVoice::refreshKeys()
	{
		keyDown = pedalSustained = false;
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			keyDown |= keyHeld(i);
			pedalSustained |= latched[i];
		}
	}

	void ModularVoice::liftKey(int i, bool pedal)
	{
		if (pedal)
		{
			latched[i] = true;
			exciters[i].noteOff();
		}
		else
		{
			latched[i] = false;
			releaseModule(i);
		}
		refreshKeys();
	}

	void ModularVoice::liftPedal(unsigned modules)
	{
		for (int i = 0; i < NUM_MODULES; ++i)
			if (latched[i] && (modules >> i & 1u) != 0)
				liftKey(i, false);
	}

	void ModularVoice::triggerModule(int moduleIdx, int noteNum, double vel, const Model &m, double sr, const StepTouch &touch)
	{
		if (moduleIdx < 0 || moduleIdx >= NUM_MODULES || !Drums::answers(m.modules[moduleIdx], noteNum))
			return;

		active = true;
		age = 0.0;
		silenceTime = 0.0;
		setTiming(sr);

		keyShift[moduleIdx] = note >= 0 ? shiftOf(m.modules[moduleIdx]) : 0; // the sequencer writes the notes themselves
		retune(m);
		moduleF0[moduleIdx] = keyFrequency(moduleIdx, noteNum);
		soundingKey[moduleIdx] = noteNum;
		strokeKey[moduleIdx] = noteNum;
		strokes[moduleIdx] = Drums::stroke(m.modules[moduleIdx], noteNum);
		moduleHasNote[moduleIdx] = true;
		moduleKeyboardPosition[moduleIdx] = keyboardPosition(noteNum);
		gliding[moduleIdx] = false;
		moduleVelocity[moduleIdx] = vel;
		readBreath(moduleIdx, m);
		setTouch(moduleIdx, touch);
		fingerPosition[moduleIdx] = 0.0;
		landKnobs(moduleIdx, m);
		rebuildBody(moduleIdx, m);
		beginAttack(moduleIdx, m);
		if (!touch.words.silent())
			say(moduleIdx, touch.words, touch.lead);
	}

	// The first control tick knows the transport phase before the first sample of the attack.
	void ModularVoice::beginAttack(int i, const Model &m)
	{
		++attacks[i];
		if (Drums::playsStrokes(m.modules[i]))
			struckKeys[i] |= 1u << Drums::padOf(strokeKey[i]);
		// A new stroke replaces this wire's key history, never another module's.
		openKey[i] = -1;
		fingerPosition[i] = 0.0;
		const auto &module = m.modules[i];
		if (keyboardKey[i] >= 0 && courses::pulledLayout(m.noteMaps[i].stringSet) && legato(module.voicing) && module.exciter == ExciterPluck)
		{
			const double pitch = temperaments[i].note(keyboardKey[i] + keyShift[i]) + module.pitchOffset;
			const auto set = m.noteMaps[i].stringSet;
			const int wire = StringSetSolver::select(set, Tuning::noteFrequency(pitch), module.stringCourse);
			if (wire >= 0 && pitch == StringSetSolver::openKey(set, wire))
			{
				openKey[i] = keyboardKey[i];
				openLength[i] = StringSetSolver::wire(set, wire).length;
			}
		}
		fretKeys[i].reset();
		if (keyboardKey[i] >= MIDI_NOTE_MIN)
			fretKeys[i].set(keyboardKey[i] - MIDI_NOTE_MIN);
		chordKeys[i] = fretKeys[i];
		chordDeadline[i] = keyboardClock + meend::CHORD_WINDOW_SECONDS;
		gestures[i] = {0.0, 0.0, keyboardClock, 0.0};
		strokeTime[i] = 0.0;
		bodyStale[i] |= Drums::playsStrokes(module); // the hand lands elsewhere on the same head
		controlCountdown = 0;
		awake[i] = true;
		broken[i] = false;
		bodyStale[i] |= leaves(i); // no time left to fade
		dropped[i] = turning[i] = false;
		moduleGain[i] = leaning[i] = 1.0;
		moduleSilence[i] = 0.0;
		pendingAttack[i] = m.modules[i].geom != GEOM_OFF;
		said[i] = {};
		saidLead[i] = Utterance::AT_ONCE;
		drawnPitch[i] = wavePitch[i] = 0.0;
		moduleHeld[i] = true;
		strokeHold[i] = 0.0;
		moduleDamper[i] = keyDamping(i, m);
		bodies[i].setExtraDamping(0.0, dt);
	}

	void ModularVoice::setTouch(int i, const StepTouch &touch)
	{
		moduleTouch[i] = touch;
		moduleStrikeZone[i] = touch.strikeZone;
		moduleHardnessAmount[i] = touch.hardness;
	}

	double ModularVoice::keyDamping(int i, const Model &m) const
	{
		const auto params = moduleParams(i, m);
		double damping = params.release;
		const auto &jawari = m.noteMaps[i].jawari;
		// A plucked drone has no key damper. Reserve travel above the factory
		// position for an intentional mute and keep full damping available.
		if (jawari && jawari->spring > 0.0 && params.exciter == ExciterPluck)
			damping = std::max(0.0, damping - DEFAULT_DAMPER) / (1.0 - DEFAULT_DAMPER);
		return damping * DAMPER_MAX_DECAY;
	}

	bool ModularVoice::takeDivergence()
	{
		const bool happened = diverged;
		diverged = false;
		return happened;
	}

	bool ModularVoice::glideModule(const Model &m, int moduleIdx, int noteNum, const StepTouch &touch, double vel)
	{
		// A hand cannot slide from one stroke to the next, nor a breath from one pipe to another: they strike again.
		if (moduleIdx < 0 || moduleIdx >= NUM_MODULES || !moduleHeld[moduleIdx] || Drums::playsStrokes(m.modules[moduleIdx])
			|| Flutes::separatePipes(m.modules[moduleIdx]))
			return false;
		glideTargetF0[moduleIdx] = keyFrequency(moduleIdx, noteNum);
		if (Flutes::is(m.modules[moduleIdx]) || Reeds::is(m.modules[moduleIdx]))
		{
			leapRegister(moduleIdx, m);
			fingers[moduleIdx].start(moduleF0[moduleIdx], glideTargetF0[moduleIdx], moduleVelocity[moduleIdx], vel < 0.0 ? moduleVelocity[moduleIdx] : vel, m.modules[moduleIdx].blow.slide);
			takeBreath(moduleIdx);
		}
		else
			fingers[moduleIdx].stop();
		if (vel >= 0.0 && speaker(moduleIdx) != nullptr) // an accent, on the same breath
			moduleVelocity[moduleIdx] = vel;
		exciters[moduleIdx].slur();
		soundingKey[moduleIdx] = noteNum;
		setTouch(moduleIdx, touch);
		moduleDamper[moduleIdx] = keyDamping(moduleIdx, m);
		gliding[moduleIdx] = true;
		if (exciters[moduleIdx].drawsLines()) // the muscles of a singer slide by themselves
			moduleF0[moduleIdx] = glideTargetF0[moduleIdx];
		bodyStale[moduleIdx] = true;
		return true;
	}

	// The fingers cover one register of a pipe, its first harmonic apart from the next: past it the breath leaps, and they only make what
	// is left. The same fingers play F4, F5 and F6 on a flute (Almeida, Chow, Smith & Wolfe, JASA 126, 2009).
	void ModularVoice::leapRegister(int i, const Model &m)
	{
		constexpr double NEARLY = 0.95; // an octave tuned a little short is one
		const auto &module = m.modules[i];
		if (Flutes::natural(module) || !module.keytrack)
			return;
		const int times = module.geom == GEOM_CLOSED_TUBE ? 3 : 2;
		const double way = std::log2(glideTargetF0[i] / moduleF0[i]) / std::log2(times);
		if (std::abs(way) < NEARLY)
			return;
		const int leaps = static_cast<int>(std::lround(way));
		const double ratio = std::pow(times, std::abs(leaps));
		bodies[i].leap(static_cast<int>(std::lround(ratio)), leaps > 0, Flutes::is(module));
		moduleF0[i] *= leaps > 0 ? ratio : 1.0 / ratio;
	}

	// One control interval of the glide: the remaining interval (in pitch) decays exponentially, like the 303's
	// pitch voltage through its RC. Returns true when the module's frequency moved.
	bool ModularVoice::advanceGlide(int i)
	{
		if (!gliding[i])
			return false;
		if (fingers[i].isMoving())
		{
			fingers[i].advance(LFO_CONTROL_INTERVAL_SAMPLES * dt);
			moduleF0[i] = fingers[i].frequency();
			moduleVelocity[i] = fingers[i].velocity();
			moduleKeyboardPosition[i] = keyboardPosition(Tuning::noteOf(moduleF0[i]) - keyShift[i]);
			gliding[i] = fingers[i].isMoving();
			return true;
		}
		const double remaining = SEMITONES_PER_OCTAVE * std::log2(glideTargetF0[i] / moduleF0[i]) * glideKeep;
		if (std::abs(remaining) < SLIDE_SETTLED_SEMITONES)
		{
			moduleF0[i] = glideTargetF0[i];
			gliding[i] = false;
		}
		else
			moduleF0[i] = glideTargetF0[i] * std::pow(2.0, -remaining / SEMITONES_PER_OCTAVE);
		moduleKeyboardPosition[i] = keyboardPosition(Tuning::noteOf(moduleF0[i]) - keyShift[i]);
		return true;
	}

	void ModularVoice::releaseModule(int moduleIdx)
	{
		if (moduleIdx < 0 || moduleIdx >= NUM_MODULES || !moduleHeld[moduleIdx])
			return;
		exciters[moduleIdx].noteOff();
		moduleHeld[moduleIdx] = false;
		bodies[moduleIdx].setExtraDamping(moduleDamper[moduleIdx], dt);
	}

	// Everything the module holds goes back to rest; it sounds again from its next note.
	void ModularVoice::silenceModule(int moduleIdx)
	{
		exciters[moduleIdx].stop();
		stillBody(moduleIdx);
		pendingAttack[moduleIdx] = false;
		moduleHeld[moduleIdx] = awake[moduleIdx] = roused[moduleIdx] = dropped[moduleIdx] = turning[moduleIdx] = false;
		moduleSilence[moduleIdx] = throughAir[moduleIdx] = 0.0;
		moduleGain[moduleIdx] = 1.0;
		bodyStale[moduleIdx] = false;
		moduleHasNote[moduleIdx] = false;
		moduleKeyboardPosition[moduleIdx] = 0.0;
		moduleStrikeZone[moduleIdx] = moduleHardnessAmount[moduleIdx] = SEQ_ARTICULATION_INHERIT;
		modOut[moduleIdx] = modOutL[moduleIdx] = modOutR[moduleIdx] = 0.0;
	}

	void ModularVoice::dropModule(int i)
	{
		if (asleep(i))
			return;
		pendingAttack[i] = false;
		gliding[i] = false;
		liftKey(i, false);
		keyboardKey[i] = -1;
		dropped[i] = true; // what makes it sound goes on while it fades: a breath cut off at once would be a blow
	}

	void ModularVoice::showBodies()
	{
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			others->moves[i] = active && !asleep(i) ? bodies[i].couplingDisplacement() : 0.0;
			others->stiffness[i] = active && !asleep(i) ? bodies[i].fundamentalStiffness() : 0.0;
			if (active && !asleep(i))
				others->gone[i] = std::max(1.0 - moduleGain[i], others->gone[i] - dt / BODY_TURN_SECONDS);
		}
	}

	unsigned ModularVoice::hearCalls(const Model &m, double sr)
	{
		unsigned woken = 0;
		for (int i = 0; i < NUM_MODULES; ++i)
			if (others->called[i] && !roused[i] && m.modules[i].geom != GEOM_OFF)
			{
				if (!active)
					arm(m, sr);
				rouse(i, m);
				woken |= 1u << i;
			}
		return woken;
	}

	void ModularVoice::rouse(int i, const Model &m)
	{
		temperaments[i] = m.temperaments[i];
		keyShift[i] = 0;
		moduleF0[i] = keyFrequency(i, answerKey[i]);
		soundingKey[i] = strokeKey[i] = answerKey[i];
		moduleKeyboardPosition[i] = keyboardPosition(answerKey[i]);
		moduleHasNote[i] = roused[i] = true;
		moduleSilence[i] = 0.0;
		moduleGain[i] = leaning[i] = 1.0;
		placed[i] = false;
		landKnobs(i, m);
		stillBody(i);
		rebuildBody(i, m);
		controlCountdown = 0;
	}

	void ModularVoice::retireModules()
	{
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			if (leaves(i))
			{
				moduleGain[i] -= dt / (dropped[i] ? SOUND_CHANGE_FADE_SECONDS : BODY_TURN_SECONDS);
				if (moduleGain[i] > 0.0)
					continue;
				if (dropped[i])
					silenceModule(i);
				else
					controlCountdown = 0; // the other one takes its place before it is heard
				moduleGain[i] = 0.0; // the springs that join it to the others tighten again little by little
				turning[i] = false;
				bodyStale[i] = true;
				continue;
			}
			moduleGain[i] = std::min(1.0, moduleGain[i] + dt / BODY_TURN_SECONDS);
			if (!awake[i])
			{
				roused[i] |= answers == Answers::Here && sympathy.reaches(i);
				if (!roused[i])
					continue;
				const bool called = answers == Answers::Shared ? others->called[i] : sympathy.reaches(i);
				moduleSilence[i] = !called && std::abs(modOut[i]) < SILENCE_THRESHOLD ? moduleSilence[i] + dt : 0.0;
				if (moduleSilence[i] >= SILENCE_HOLD_SECONDS)
					silenceModule(i);
				continue;
			}
			const bool canSleep = !moduleHeld[i] && !pendingAttack[i] && age > SILENCE_MIN_AGE_SECONDS &&
				!exciters[i].isActive() && !sympathy.reaches(i);
			moduleSilence[i] = canSleep && std::abs(modOut[i]) < SILENCE_THRESHOLD ? moduleSilence[i] + dt : 0.0;
			if (moduleSilence[i] >= SILENCE_HOLD_SECONDS)
				silenceModule(i);
		}
	}

	void ModularVoice::release()
	{
		keyDown = false;
		pedalSustained = false;
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			latched[i] = false;
			releaseModule(i);
		}
	}

	void ModularVoice::sustainRelease()
	{
		if (!keyDown)
			return;
		keyDown = false;
		pedalSustained = true;
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			latched[i] = moduleHeld[i];
			exciters[i].noteOff();
		}
	}

	void ModularVoice::applyPedal(const PedalLifts &lifts)
	{
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			const double lift = lifts[static_cast<std::size_t>(i)];
			pedalDown[i] = damper::holds(lift);
			if (moduleHasNote[i] && bodies[i].pianoKey() >= 0 && (!moduleHeld[i] || latched[i]))
				bodies[i].setExtraDamping(moduleDamper[i] * (1.0 - lift), dt);
		}
	}

	double ModularVoice::grip(int module, double lift, bool answering)
	{
		if (!active || !moduleHasNote[module] || (answering || answers == Answers::Shared ? asleep(module) : !awake[module]))
			return 0.0;
		const bool holds = moduleHeld[module] || answers == Answers::Shared || bodies[module].pianoKey() < 0 || bodies[module].undamped() || lift > 0.0;
		leaning[module] = std::clamp(leaning[module] + (holds ? dt : -dt) / BODY_TURN_SECONDS, 0.0, 1.0);
		return leaning[module] * fadeGain * moduleGain[module];
	}

	void ModularVoice::fadeOut(double sr)
	{
		fadeStep = 1.0 / std::max(1.0, VOICE_STEAL_FADE_SECONDS * sr);
	}

	bool ModularVoice::anyModuleHeld() const
	{
		for (bool h : moduleHeld)
		{
			if (h)
				return true;
		}
		return false;
	}

	void ModularVoice::retune(const Model &m)
	{
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			if (temperaments[i] == m.temperaments[i])
				continue;
			const int key = soundingKey[i] + keyShift[i];
			const double ratio = m.temperaments[i].ratio(key) / temperaments[i].ratio(key);
			moduleF0[i] *= ratio;
			glideTargetF0[i] *= ratio;
			fingers[i].retune(ratio);
			bodyStale[i] = true;
			temperaments[i] = m.temperaments[i];
		}
	}

	void ModularVoice::updateLiveParams(const Model &m, double sr, unsigned turned)
	{
		setTiming(sr);
		retune(m);
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			const bool routed = routedFrom(i, m.modules[i]);
			if (!routed && moduleHeld[i])
			{
				pendingAttack[i] = false;
				gliding[i] = false;
				liftKey(i, false);
				keyboardKey[i] = -1;
			}
			if (m.modules[i].geom == GEOM_OFF)
			{
				pendingAttack[i] = false;
				if (bodies[i].getModeCount() > 0)
					dropModule(i);
				else
					exciters[i].stop();
			}
			if (aside[i] || dropped[i])
				continue;
			const bool unheard = asleep(i) || pendingAttack[i];
			if (unheard)
			{
				knobs[i].land(m.modules[i]);
				film[i].land(m.modules[i].jet.membraneAt);
				pulls[i].rest();
			}
			else
			{
				knobs[i].aim(m.modules[i]);
				film[i].aim(m.modules[i].jet.membraneAt);
				if (Reeds::is(m.modules[i]))
					pulls[i].from(bodies[i].reedPull() - NoteScaling::pull(m.noteMaps[i], bodies[i].askedFrequency(), reedFreed[i]));
				else
					pulls[i].rest();
			}
			turning[i] = !unheard && (turning[i] || (turned >> i & 1u) != 0);
			if ((turned >> i & 1u) != 0)
			{
				const auto landed = strokes[i];
				strokes[i] = Drums::stroke(m.modules[i], strokeKey[i]);
				strokes[i].keepBlow(landed);
			}
			atRest[i] = (turned >> i & 1u) != 0 ? bodies[i].geometry() != GEOM_STRING || m.modules[i].geom != GEOM_STRING : atRest[i] && turning[i];
			if (!turning[i])
				rebuildBody(i, m);
		}
		controlCountdown = 0;
	}

	BodyModuleParams ModularVoice::moduleParams(int i, const Model &m) const
	{
		BodyModuleParams params = m.modules[i];
		knobs[i].apply(params);
		params.jet.membraneAt = film[i].place();
		params.pullLeft = pulls[i].left();
		params.lipsFreed = reedFreed[i];
		params.airway = params.usesMouth() ? mouths[i].air() : nullptr;
		StepCurves::apply(moduleTouch[i], params);
		params.stroke = strokes[i];
		if (!Drums::rests(params.stroke, moduleHeld[i], strokeTime[i]))
		{
			params.stroke.palm = 0.0;
			params.stroke.finger = -1.0;
		}
		params.pitchOffset += Drums::bend(params.stroke, strokeTime[i]);
		if (fingerPosition[i] > 0.0 && courses::pulledLayout(m.noteMaps[i].stringSet) && params.exciter == ExciterPluck)
		{
			params.pick = m.noteMaps[i].finger;
			params.pos = fingerPosition[i];
			params.pulledOff = true;
		}
		if (moduleStrikeZone[i] > SEQ_ARTICULATION_INHERIT)
		{
			// From one stroke of a drum to the next the hand is elsewhere: the zone may go beyond the knob to reach the whole head.
			const double zone = params.geom == GEOM_MEMBRANE ? moduleStrikeZone[i] : std::clamp(moduleStrikeZone[i], 0.0, 1.0);
			params.pos = PARAM_POSITION_MIN + zone * (PARAM_POSITION_MAX - PARAM_POSITION_MIN);
		}
		if ((m.noteMaps[i].pianoKeys || params.felt) && moduleHardnessAmount[i] >= 0.0)
			params.hardness *= std::clamp(moduleHardnessAmount[i], 0.0, 1.0);
		if (m.noteMaps[i].active && courses::pressedLayout(m.noteMaps[i].stringSet))
			params.meend = params.bendRange > 0 ? getMeend(i) : 0.0;
		if (m.noteMaps[i].active && courses::pulledLayout(m.noteMaps[i].stringSet))
			params.meend = !keyHeld(i) && note >= 0 && !pendingAttack[i] ? bodies[i].meend()
				: keyPull[i] + (1.0 - keyPull[i]) * (params.bendRange > 0 ? getMeend(i) : 0.0);
		params.bend = bendOf(i, params);
		return params;
	}

	void ModularVoice::moveWheels(double elapsed, const Model &m)
	{
		const double turn = 1.0 - std::exp(-elapsed / wheels::SMOOTHING_SECONDS), press = 1.0 - std::exp(-elapsed / touch::SMOOTHING_SECONDS);
		for (std::size_t i = 0; i < hands.size(); ++i)
		{
			const auto &to = hands[i];
			auto &now = handsNow[i];
			now.wheel += (to.wheel - now.wheel) * turn;
			if (std::abs(to.wheel - now.wheel) < wheels::SETTLED)
				now.wheel = to.wheel;
			now.pressure += (to.pressure - now.pressure) * press;
			const bool scored = scoredBreath[i] >= 0.0, wheelLies = scored && BreathHand::byWheel(m.modules[i]); // a written breath is not pushed twice
			now.vibrato += ((wheelLies ? 0.0 : to.vibrato) - now.vibrato) * press;
			now.swept = wheelLies ? now.vibrato : std::max(now.swept, now.vibrato);
			now.blown = BreathHand::follow(now.blown, scored ? scoredBreath[i] : to.blown, press);
		}
		vibratoPhase = std::fmod(vibratoPhase + elapsed * wheels::VIBRATO_HZ, 1.0);
	}

	double ModularVoice::bendOf(int i, const BodyModuleParams &p) const
	{
		if (note < 0 || p.bendRange <= 0)
			return 0.0;
		const bool ownHand = p.keytrack && p.geom == GEOM_STRING && (courses::pulledLayout(p.stringSet) || courses::pressedLayout(p.stringSet));
		const auto &now = handsNow[static_cast<std::size_t>(i)];
		const bool blown = Flutes::is(p) || Reeds::is(p), lips = p.exciter == ExciterLips;
		const bool ownWheel = (blown && (p.blow.wheelBlows || p.blow.wheelFrees)) || (lips && p.lips.wheel != lipwheels::Vibrato) || (SungBreath::is(p) && (p.vocal.wheelBlows || p.vocal.wheelStirs));
		return (ownHand || (blown && p.blow.wheelOpens) || (lips && p.lips.wheelTightens) ? 0.0 : now.wheel * p.bendRange) + (ownWheel ? 0.0 : hands[static_cast<std::size_t>(i)].vibrato) * wheels::VIBRATO_SEMITONES * std::sin(2.0 * PI * vibratoPhase);
	}

	void ModularVoice::landKnobs(int i, const Model &m)
	{
		bodyStale[i] |= knobs[i].land(m.modules[i]) || film[i].place() != m.modules[i].jet.membraneAt || pulls[i].left() != 0.0;
		pulls[i].rest();
		film[i].land(m.modules[i].jet.membraneAt);
	}

	void ModularVoice::stillBody(int i)
	{
		bodies[i].reset();
		bells[i].reset();
		film[i].reset();
		headAir[i].reset();
		lid[i].reset();
		snareBeds[i].reset();
		strokeScales[i].reset();
		atRest[i] = false;
	}

	void ModularVoice::rebuildBody(int i, const Model &m)
	{
		if (atRest[i])
			stillBody(i);
		const auto params = moduleParams(i, m);
		bodies[i].setup(params, bodyNote(i, params), sampleRate, true, &m.noteMaps[i]);
		bodyStale[i] = false;
	}

	void ModularVoice::restoreBody(int i, const Model &m)
	{
		if (bodyStale[i])
			rebuildBody(i, m);
	}

	void ModularVoice::updateModulation(const Model &m, double transportPpq, double bpm, double barQuarters, double barOrigin)
	{
		const double elapsed = dt * LFO_CONTROL_INTERVAL_SAMPLES;
		moveWheels(elapsed, m);
		// Whether or not their module sounds here: they may move another one, and the next attack finds them where they should be.
		moving.advance(m.gestures, [&m](int gesture) -> const LfoParams & { return m.modules[gesture / LFOS_PER_MODULE].lfoAt(gesture % LFOS_PER_MODULE); },
			elapsed, transportPpq, bpm, barQuarters);

		bool strokeLands = false;
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			if (strokeHold[i] > 0.0 && (strokeHold[i] -= elapsed) <= 0.0)
				liftKey(i, pedalDown[i]);
			if (leaves(i))
				continue;
			lid[i].follow(m.noteMaps[i]);
			if (m.modules[i].geom == GEOM_OFF && !snareBeds[i].isActive() && !gliding[i])
				continue;
			const auto &gesture = gestures[i];
			if (keyHeld(i) && keyPull[i] != gesture.target && gesture.duration > 0.0)
			{
				const double phase = (keyboardClock - gesture.onset) / gesture.duration;
				keyPull[i] = phase >= 1.0 ? gesture.target
					: gesture.start + (gesture.target - gesture.start) * Meend::progress(m.noteMaps[i].timing, phase);
			}
			const bool rested = Drums::rests(strokes[i], handRests[i], strokeTime[i]);
			strokeTime[i] += elapsed;
			handRests[i] = moduleHeld[i];
			// The hand leaves the head, which rings on without it.
			bodyStale[i] |= rested && !Drums::rests(strokes[i], handRests[i], strokeTime[i]);
			bodyStale[i] |= knobs[i].advance(elapsed);
			bodyStale[i] |= film[i].advance(elapsed);
			bodyStale[i] |= pulls[i].advance(elapsed);
			const double freed = Reeds::freed(m.modules[i], handsNow[static_cast<std::size_t>(i)]);
			bodyStale[i] |= freed != reedFreed[i];
			reedFreed[i] = freed;
			auto params = moduleParams(i, m);
			panOffset[i] = 0.0;
			if (asleep(i))
			{
				placed[i] = false;
				continue;
			}

			// The heel of a hand is still pressing the head.
			bodyStale[i] |= Drums::bending(params.stroke, strokeTime[i] - elapsed);
			// A gliding module changes body on its way.
			if (advanceGlide(i))
				bodyStale[i] = true;
			bool bodyChanged = false;
			if (gestureSource != nullptr)
			{
				GestureFrame frame;
				gestureSource->gestures(i, transportPpq, frame);
				bodyChanged = GestureTargets::apply(frame, params);
				scoredBreath[i] = frame.moved[BREATH_LANE] ? static_cast<double>(frame.travel[BREATH_LANE]) : -1.0;
			}
			if (routedFrom(i, params))
				for (int k = 0; k < m.gestures.moved[static_cast<std::size_t>(i)]; ++k)
				{
					const auto &knob = m.gestures.knobs[static_cast<std::size_t>(i)][static_cast<std::size_t>(k)];
					if (const auto amount = moving.given(knob.source))
						bodyChanged |= applyLfoModulation(i, knob.target, params, *amount);
				}
			if (gestureSource != nullptr)
			{
				if (moduleHeld[i])
				{
					const double pitch = gestureSource->pitchOf(i, soundingKey[i], transportPpq);
					bodyChanged |= pitch != drawnPitch[i];
					drawnPitch[i] = pitch;
					// The line can be freed, held or moved while it sounds: the voice glides to its wave.
					const double wave = gestureSource->waveOf(i, soundingKey[i], transportPpq);
					bodyChanged |= wavePitch[i] != 0.0;
					wavePitch[i] += (wave - wavePitch[i]) * (elapsed / (serpent::GLIDE + elapsed));
					if (wave == 0.0 && std::abs(wavePitch[i]) < feel::REST_ENERGY)
						wavePitch[i] = 0.0;
				}
				params.pitchOffset += drawnPitch[i] + wavePitch[i];
				bodyChanged |= drawnPitch[i] != 0.0 || wavePitch[i] != 0.0;
			}
			bodyChanged |= holdMouth(i, params, elapsed);
			// A sitar pull changes the wire's tension, like an LFO changes a knob.
			bodyChanged |= params.meend != bodies[i].meend() || params.bend != bodies[i].bend();
			if (bodyChanged)
			{
				if (atRest[i])
					stillBody(i);
				bodies[i].setup(params, bodyNote(i, params), sampleRate, true, &m.noteMaps[i]);
				bodyStale[i] = true;
			}
			else
				restoreBody(i, m);

			// A strike follows the incoming hand immediately. A held drive
			// follows continuously, including when Feel returns to rest.
			if (motion && moduleHasNote[i])
			{
				auto &dial = motion[i];
				const auto follow = [&](double &offset, double target)
				{
					if (pendingAttack[i])
						offset = target;
					else
						offset += (target - offset) * (elapsed / (feel::INPUT_REST + elapsed));
					if (std::abs(offset) < feel::REST_ENERGY)
						offset = 0.0;
				};
				follow(forceOffset[i], dial.force);
				const bool live = moduleHeld[i] || pendingAttack[i];
				const bool inherited = moduleHardnessAmount[i] < 0.0;
				follow(contactOffset[i], inherited ? dial.hardness : 0.0);
				if (live)
				{
					dial.quietForce = 0;
					if (inherited)
						dial.quietHardness = 0;
				}
				FeelMotion::move(params.force, PARAM_FORCE_MIN, PARAM_FORCE_MAX, forceOffset[i],
					live && dial.force != 0.0 ? &dial.playedForce : nullptr);
				if (inherited)
					FeelMotion::move(params.hardness, PARAM_UNIT_MIN, PARAM_UNIT_MAX, contactOffset[i],
						live && dial.hardness != 0.0 ? &dial.playedHardness : nullptr);
			}
			hesitate(i, m, params, transportPpq, elapsed);
			auto context = excitation(i, params);
			// A held breath still has headroom in the player's effort when
			// the instrument's force knob is already at its upper stop.
			if (motion && moduleHasNote[i] && params.exciter == ExciterLips && forceOffset[i] > 0.0)
				context.velocity += forceOffset[i] * (params.force / PARAM_FORCE_MAX) * (1.0 - context.velocity);
			context.shake = shaking::cadence(params.shakeCadence, transportPpq, bpm);
			if (bpm > 0.0)
			{
				const double beat = SECONDS_PER_MINUTE / bpm;
				context.bars = {barQuarters * beat, (transportPpq - barOrigin) / barQuarters, barQuarters};
				context.bars.heard = musicPlays;
				if (gestureSource != nullptr)
					context.bars.rest = beat * gestureSource->untilRest(i, transportPpq);
			}
			if (context.bore > 0.0)
				bells[i].tune(context.bore, sampleRate);
			else
				bells[i].reset();
			if (context.flute && context.jet.membraneAt > 0.0)
				film[i].tune(params.thickness, context.frequency, context.velocityOf(flutes::FORCE, 1.0), sampleRate);
			else
				film[i].leave();
			headAir[i].configure(Drums::radius(params), sampleRate);
			const bool struck = pendingAttack[i];
			strokeLands |= struck;
			if (struck)
			{
				pendingAttack[i] = false;
				exciters[i].noteOn(params.exciter, context);
				if (!moduleHeld[i] || latched[i])
					exciters[i].noteOff();
			}
			else
				exciters[i].update(context);
			if (drivesSnareUnit(params.geom) || snareBeds[i].isActive())
			{
				snareBeds[i].configure(snareUnit(params), sampleRate);
				strokeScales[i].setDecay(bodies[i].getLowestDamping(), dt);
			}

			// Pan, keyboard position and modulation change together at the control rate.
			double pan = std::clamp(params.pan + panOffset[i], -1.0, 1.0);
			if (moduleHasNote[i])
			{
				const double direction = std::clamp(params.keySpread, -1.0, 1.0) * moduleKeyboardPosition[i];
				const double availablePan = direction < 0.0 ? pan + 1.0 : 1.0 - pan;
				pan += direction * availablePan;
			}
			PanLaw::gains(pan, panLeft[i], panRight[i]);
			if (struck || !placed[i])
			{
				heardLeft[i].snap(panLeft[i]);
				heardRight[i].snap(panRight[i]);
				placed[i] = true;
			}
		}

		// Bodies may have been set up again (note, parameters, LFO): refresh the bridge springs.
		unsigned there = 0;
		for (int i = 0; i < NUM_MODULES; ++i)
			there |= answers == Answers::Here || (answers == Answers::Shared ? roused[i] : awake[i]) ? 1u << i : 0u;
		sympathy.configure(m.coupling, bodies, strokeLands, there);
		if (answers == Answers::Elsewhere)
			threads.configure(m.coupling, bodies, awake, broken, *others);
	}

	bool ModularVoice::applyLfoModulation(int i, int target, BodyModuleParams &modParams, double lfoVal)
	{
		switch (target)
		{
		case LfoPitch:
			modParams.pitchOffset = shifted(modParams.pitchOffset, lfoVal, LFO_PITCH_DEPTH_SEMITONES, PARAM_PITCH_MIN, PARAM_PITCH_MAX);
			break;
		case LfoTension:
			modParams.tension = scaled(modParams.tension, lfoVal, PARAM_TENSION_MIN, PARAM_TENSION_MAX);
			break;
		case LfoSize:
			modParams.size = scaled(modParams.size, lfoVal, PARAM_SIZE_MIN, PARAM_SIZE_MAX);
			break;
		case LfoThickness:
			modParams.thickness = scaled(modParams.thickness, lfoVal, PARAM_THICKNESS_MIN, PARAM_THICKNESS_MAX);
			break;
		case LfoShape:
			modParams.shape = shifted(modParams.shape, lfoVal, LFO_UNIT_DEPTH, PARAM_UNIT_MIN, PARAM_UNIT_MAX);
			break;
		case LfoPosition:
			modParams.pos = shifted(modParams.pos, lfoVal, LFO_POSITION_DEPTH, PARAM_POSITION_MIN, PARAM_POSITION_MAX);
			break;
		case LfoPickup:
			modParams.pickup = shifted(modParams.pickup, lfoVal, LFO_POSITION_DEPTH, PARAM_POSITION_MIN, PARAM_POSITION_MAX);
			break;
		case LfoLoss:
			modParams.loss = scaled(modParams.loss, lfoVal, PARAM_LOSS_MIN, PARAM_LOSS_MAX);
			break;
		case LfoTilt:
			modParams.tilt = shifted(modParams.tilt, lfoVal, LFO_TILT_DEPTH, PARAM_TILT_MIN, PARAM_TILT_MAX);
			break;
		case LfoPan:
			panOffset[i] = lfoVal * LFO_PAN_DEPTH;
			return false;
		case LfoForce:
			modParams.force = scaled(modParams.force, lfoVal, PARAM_FORCE_MIN, PARAM_FORCE_MAX);
			return false;
		case LfoHardness:
			modParams.hardness = shifted(modParams.hardness, lfoVal, LFO_UNIT_DEPTH, PARAM_UNIT_MIN, PARAM_UNIT_MAX);
			return false;
		case LfoHarmonic:
			modParams.harmonic = shifted(modParams.harmonic, lfoVal, LFO_UNIT_DEPTH * (vocal::LAST_PARTIAL - vocal::FIRST_PARTIAL),
				vocal::FIRST_PARTIAL, vocal::LAST_PARTIAL);
			break;
		case LfoCall:
		case LfoCallPitch:
		case LfoToot:
		case LfoNose:
		case LfoShut:
			modParams.lips.modulate(target, lfoVal);
			return false;
		default:
			if (double *organ = modParams.mouth.organ(target))
				*organ = shifted(*organ, lfoVal, LFO_UNIT_DEPTH, PARAM_UNIT_MIN, PARAM_UNIT_MAX);
			return false; // the mouth tells when it has moved (holdMouth)
		}

		return true;
	}

	bool ModularVoice::anyExciterActive() const
	{
		for (const auto &e : exciters)
		{
			if (e.isActive())
				return true;
		}
		return false;
	}

	void ModularVoice::shine(SoundLight &light, const Model &m, int string) const
	{
		if (!active)
			return;
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			if (asleep(i))
				continue;
			auto &module = light.modules[static_cast<std::size_t>(i)];
			shineString(module.strings, i, m, bodies[i].shine(module, dt, m.noteMaps[i].path(fadeGain * moduleGain[i]), bells[i].open() || headAir[i].enabled()),
						m.modules[i].autoTanpura ? string : -1);
		}
	}

	// A pull changes the pitch of a string, not where the finger stops it.
	void ModularVoice::shineString(StringsLight &light, int i, const Model &m, double power, int string) const
	{
		const auto &map = m.noteMaps[i];
		if (!map.active)
			return;
		const double hz = transposed(moduleF0[i], m.modules[i]);
		const auto &note = map.notes[NoteScaling::wireNote(hz)];
		if (string < 0)
			string = note.string;
		if (string >= 0)
			light.played[static_cast<std::size_t>(string)].add(power, note.open > 0.0 ? std::min(1.0, note.open / hz) : 1.0);
	}

	// Whoever says words is heard by the air of the mouth: its body only carries them to the others.
	double ModularVoice::bodyHeard(int i, int geom)
	{
		auto &air = throughAir[i];
		const bool speaks = geom == GEOM_VOCAL_TRACT && exciters[i].speaker() != nullptr;
		if (speaks)
			air = std::min(1.0, air + dt / BODY_TURN_SECONDS);
		else if (air > 0.0 && exciters[i].isActive()) // another voice took its place
			air = std::max(0.0, air - dt / BODY_TURN_SECONDS);
		return 1.0 - air;
	}

	StereoOutput ModularVoice::tick(const Model &m, double transportPpq, double bpm, double barQuarters, double barOrigin, bool playing)
	{
		musicPlays = playing;
		if (!active)
			return {0.0, 0.0};
		age += dt;
		keyboardClock += dt;

		if (controlCountdown <= 0)
		{
			updateModulation(m, transportPpq, bpm, barQuarters, barOrigin);
			controlCountdown = LFO_CONTROL_INTERVAL_SAMPLES;
		}
		--controlCountdown;

		double coupling[NUM_MODULES];
		sympathy.computeForces(bodies, moduleGain, coupling);
		if (answers == Answers::Elsewhere)
		{
			double holds[NUM_MODULES];
			for (int i = 0; i < NUM_MODULES; ++i)
				holds[i] = awake[i] ? moduleGain[i] * fadeGain : 0.0;
			threads.exchange(bodies, holds, *others, coupling);
		}
		else if (answers == Answers::Shared)
			for (int i = 0; i < NUM_MODULES; ++i)
				coupling[i] += others->push[i];

		double v[NUM_MODULES];
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			if (asleep(i) || (m.modules[i].geom == GEOM_OFF && !dropped[i] && !snareBeds[i].isActive()))
			{
				v[i] = 0.0;
				continue;
			}
			const double excitationForce = exciters[i].next(exciters[i].needsDrivePoint() ? bodies[i].drivePoint(dt, exciters[i].usesHammer() ? coupling[i] : 0.0) : DrivePoint{});
			if (bodies[i].hasBells())
			{
				const unsigned collisions = exciters[i].collisions();
				if (collisions != bellCollisions[i])
				{
					bellCollisions[i] = collisions;
					// A linear congruential step: neighbouring collisions land on unrelated bells.
					bodies[i].strikeBell(collisions == 0 ? -1 : static_cast<int>((collisions * 2654435761u >> 16) % static_cast<unsigned>(bodies[i].bellCount())));
				}
			}
			bodies[i].drawAside(exciters[i].nasalFlow());
			v[i] = bodies[i].tick(excitationForce, coupling[i], dt);
			if (headAir[i].enabled())
			{
				headAir[i].shift(bodies[i].takeSpeedShift());
				v[i] = headAir[i].tick(v[i]);
			}
			if (bells[i].open())
				v[i] = bells[i].radiated(v[i] / bodies[i].getOutputGain()) * vocal::PRESSURE_LEVEL * VocalTractTopology::outputGain();
			if (film[i].enabled())
				v[i] += film[i].tick(SPEED_OF_SOUND * bodies[i].airSqueeze()) * bodies[i].getOutputGain();
			v[i] *= bodyHeard(i, m.modules[i].geom);
			if (const double nose = exciters[i].nasalSound(); nose != 0.0)
				v[i] += nose * vocal::PRESSURE_LEVEL * (m.modules[i].geom == GEOM_VOCAL_TRACT ? bodies[i].getOutputGain() : VocalTractTopology::outputGain());
			// the snare unit under the body, driven by the air the body has just pushed, before any gain of the mix
			if (snareBeds[i].isActive())
			{
				const double scale = strokeScales[i].follow(excitationForce, exciters[i].strokeGain());
				v[i] += scale * snareBeds[i].tick(bodies[i].volumeDisplacement() / scale, dt);
			}
			// Safety net: a module that diverges is silenced alone, before it reaches the others or the output.
			if (!(std::abs(v[i]) < MODULE_DIVERGENCE_LIMIT))
			{
				silenceModule(i);
				broken[i] = diverged = true;
				v[i] = 0.0;
			}
		}

		if (fadeStep > 0.0)
			fadeGain = std::max(0.0, fadeGain - fadeStep);

		StereoOutput out{0.0, 0.0};
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			double sig = lid[i].tick(v[i]) * m.modules[i].outMix * fadeGain * moduleGain[i];
			modOut[i] = sig; // The mono source that feeds room reflections stays unpanned by keyboard pitch.
			modOutL[i] = sig * heardLeft[i].toward(panLeft[i], mixer::GATE_SMOOTHING);
			modOutR[i] = sig * heardRight[i].toward(panRight[i], mixer::GATE_SMOOTHING);

			out.left += modOutL[i];
			out.right += modOutR[i];
		}

		retireModules();

		// A voice ends when it has faded out, or when nothing holds, drives or sounds in it any more.
		const double now = std::fabs(out.left) + std::fabs(out.right);
		heard = std::max(now, heard * heardKeep);
		const bool silent = now < SILENCE_THRESHOLD;
		const bool canRetire = !anyModuleHeld() && age > SILENCE_MIN_AGE_SECONDS && !anyExciterActive();
		silenceTime = canRetire && silent ? silenceTime + dt : 0.0;
		if (answers == Answers::Shared) // for as long as one of them rings, or is asked to
		{
			active = std::any_of(std::begin(roused), std::end(roused), [](bool one) { return one; });
			return out;
		}
		if ((fadeStep > 0.0 && fadeGain <= 0.0) ||
			silenceTime >= SILENCE_HOLD_SECONDS)
		{
			active = false;
			fadeStep = 0.0;
			fadeGain = 1.0;
		}

		return out;
	}
}
