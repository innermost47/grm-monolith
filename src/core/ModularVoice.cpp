// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/ModularVoice.h"
#include <algorithm>
#include <cmath>
#include "core/PanLaw.h"
#include "core/Tuning.h"
#include "models/LfoTarget.hpp"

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

		// The module's snare unit, switched off under bodies that do not drive one.
		SnareParams snareUnit(const BodyModuleParams &p)
		{
			SnareParams unit = p.snare;
			if (!drivesSnareUnit(p.geom))
				unit.strainer = 0.0;
			return unit;
		}
	}

	ModularVoice::ModularVoice()
	{
		for (int i = 0; i < NUM_MODULES; ++i)
			for (int slot = 0; slot < LFOS_PER_MODULE; ++slot)
				lfos[i][slot].seed(LFO_CHAOS_SEED + static_cast<unsigned>(i + slot * NUM_MODULES));
	}

	void ModularVoice::reset()
	{
		active = diverged = keyDown = pedalSustained = false;
		fadeGain = 1.0;
		fadeStep = 0.0;
		note = -1;
		age = silenceTime = 0.0;
		glideKeep = velocity = 0.0;
		controlCountdown = 0;

		for (int i = 0; i < NUM_MODULES; ++i)
		{
			moduleHeld[i] = false;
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
			exciters[i].stop();
			for (auto &oscillator : lfos[i])
				oscillator.reset();
			snareBeds[i].reset();
		}
	}

	void ModularVoice::setTiming(double sr)
	{
		sampleRate = sr;
		dt = 1.0 / sr;
		glideKeep = std::exp(-LFO_CONTROL_INTERVAL_SAMPLES * dt / SLIDE_TIME_CONSTANT_SECONDS);
	}

	ExcitationContext ModularVoice::excitation(int i, const BodyModuleParams &p) const
	{
		ExcitationContext c;
		c.sampleRate = sampleRate;
		c.frequency = moduleF0[i] * std::pow(2.0, p.pitchOffset / SEMITONES_PER_OCTAVE);
		c.velocity = moduleVelocity[i];
		c.vocal = p.vocal;
		c.pick = p.pick;
		c.force = std::clamp(p.force, PARAM_FORCE_MIN, PARAM_FORCE_MAX);
		const double normalizedVelocity = std::clamp(moduleVelocity[i], 0.0, 1.0);
		const double hardnessMaximum = std::clamp(p.hardness, PARAM_UNIT_MIN, PARAM_UNIT_MAX);
		const double velocityHardness = hardnessMaximum * std::pow(normalizedVelocity, MIDI_VELOCITY_HARDNESS_CURVE);
		const double stepHardness = moduleHardnessAmount[i] >= 0.0
			? hardnessMaximum * std::clamp(moduleHardnessAmount[i], 0.0, 1.0)
			: velocityHardness;
		c.hardness = moduleHardnessAmount[i] >= 0.0 && bodies[i].hammerSpec().mass > 0.0 ? hardnessMaximum : stepHardness;
		if (p.exciter == ExciterLips)
		{
			c.lips = p.lips;
			c.lipFrequency = p.geom == GEOM_VOCAL_TRACT ? c.frequency * (p.lips.toot ? 2.0 : 1.0)
				: bodies[i].lipResonance(p.lips.toot, c.frequency);
		}
		c.hammer = bodies[i].hammerSpec();
		c.pianoAmount = c.hammer.mass > 0.0 ? p.shape : 0.0;
		c.strings = bodies[i].getCourseSize();
		c.modalMass = std::max(bodies[i].getMass(), 1e-12);
		c.damping = bodies[i].getLowestDamping();
		c.coupling = bodies[i].getLowestDriveCoupling();
		return c;
	}

	void ModularVoice::arm(const Model &m, double sr)
	{
		note = -1;
		keyDown = false;
		pedalSustained = false;
		age = 0.0;
		silenceTime = 0.0;
		active = true;
		setTiming(sr);
		velocity = 0.0;
		controlCountdown = 0;
		fadeGain = 1.0;
		fadeStep = 0.0;

		for (int i = 0; i < NUM_MODULES; ++i)
		{
			moduleVelocity[i] = 0.0;
			moduleStrikeZone[i] = moduleHardnessAmount[i] = SEQ_ARTICULATION_INHERIT;
			moduleHasNote[i] = false;
			moduleKeyboardPosition[i] = 0.0;
			bodies[i].setup(m.modules[i], moduleF0[i], sr, false, &m.noteMaps[i]);
			exciters[i].stop();
			for (auto &oscillator : lfos[i])
				oscillator.reset();
			pendingAttack[i] = false;
			panOffset[i] = 0.0;
			lid[i].reset();
			bodyStale[i] = false;
			moduleHeld[i] = false;
			gliding[i] = false;
			bodies[i].setExtraDamping(0.0, dt);
			if (drivesSnareUnit(m.modules[i].geom))
				snareBeds[i].configure(snareUnit(m.modules[i]), sr);
			snareBeds[i].reset();
		}
	}

	void ModularVoice::start(const Model &m, int n, double vel, double sr)
	{
		const double f0 = Tuning::noteFrequency(n);
		for (double &f : moduleF0)
			f = f0;
		arm(m, sr);
		note = n;
		restrike(m, vel);
	}

	void ModularVoice::restrike(const Model &m, double vel)
	{
		age = silenceTime = 0.0;
		pedalSustained = false;
		keyDown = true;
		velocity = vel;

		for (int i = 0; i < NUM_MODULES; ++i)
		{
			moduleVelocity[i] = vel;
			moduleHasNote[i] = true;
			moduleKeyboardPosition[i] = keyboardPosition(note);
			if (m.modules[i].keyboardEnabled)
				beginAttack(i, m);
		}
	}

	void ModularVoice::triggerModule(int moduleIdx, int noteNum, double vel, const Model &m, double sr,
		double strikeZone, double hardness)
	{
		if (moduleIdx < 0 || moduleIdx >= NUM_MODULES)
			return;

		active = true;
		age = 0.0;
		silenceTime = 0.0;
		setTiming(sr);

		moduleF0[moduleIdx] = Tuning::noteFrequency(noteNum);
		moduleHasNote[moduleIdx] = true;
		moduleKeyboardPosition[moduleIdx] = keyboardPosition(noteNum);
		gliding[moduleIdx] = false;
		moduleVelocity[moduleIdx] = vel;
		moduleStrikeZone[moduleIdx] = strikeZone;
		moduleHardnessAmount[moduleIdx] = hardness;
		rebuildBody(moduleIdx, m);
		beginAttack(moduleIdx, m);
	}

	// The first control tick knows the transport phase before the first sample of the attack.
	void ModularVoice::beginAttack(int i, const Model &m)
	{
		controlCountdown = 0;
		pendingAttack[i] = m.modules[i].geom != GEOM_OFF;
		moduleHeld[i] = true;
		moduleDamper[i] = m.modules[i].release * DAMPER_MAX_DECAY;
		bodies[i].setExtraDamping(0.0, dt);
	}

	bool ModularVoice::takeDivergence()
	{
		const bool happened = diverged;
		diverged = false;
		return happened;
	}

	bool ModularVoice::glideModule(int moduleIdx, int noteNum, double strikeZone, double hardness)
	{
		if (moduleIdx < 0 || moduleIdx >= NUM_MODULES || !moduleHeld[moduleIdx])
			return false;
		glideTargetF0[moduleIdx] = Tuning::noteFrequency(noteNum);
		moduleStrikeZone[moduleIdx] = strikeZone;
		moduleHardnessAmount[moduleIdx] = hardness;
		gliding[moduleIdx] = true;
		bodyStale[moduleIdx] = true;
		return true;
	}

	// One control interval of the glide: the remaining interval (in pitch) decays exponentially, like the 303's
	// pitch voltage through its RC. Returns true when the module's frequency moved.
	bool ModularVoice::advanceGlide(int i)
	{
		if (!gliding[i])
			return false;
		const double remaining = SEMITONES_PER_OCTAVE * std::log2(glideTargetF0[i] / moduleF0[i]) * glideKeep;
		if (std::abs(remaining) < SLIDE_SETTLED_SEMITONES)
		{
			moduleF0[i] = glideTargetF0[i];
			gliding[i] = false;
		}
		else
			moduleF0[i] = glideTargetF0[i] * std::pow(2.0, -remaining / SEMITONES_PER_OCTAVE);
		moduleKeyboardPosition[i] = keyboardPosition(Tuning::noteOf(moduleF0[i]));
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
		bodies[moduleIdx].reset();
		lid[moduleIdx].reset();
		snareBeds[moduleIdx].reset();
		pendingAttack[moduleIdx] = false;
		moduleHeld[moduleIdx] = false;
		bodyStale[moduleIdx] = false;
		moduleHasNote[moduleIdx] = false;
		moduleKeyboardPosition[moduleIdx] = 0.0;
		moduleStrikeZone[moduleIdx] = moduleHardnessAmount[moduleIdx] = SEQ_ARTICULATION_INHERIT;
		modOut[moduleIdx] = modOutL[moduleIdx] = modOutR[moduleIdx] = 0.0;
	}

	void ModularVoice::release()
	{
		keyDown = false;
		pedalSustained = false;
		for (int i = 0; i < NUM_MODULES; ++i)
			releaseModule(i);
	}

	void ModularVoice::sustainRelease()
	{
		if (!keyDown)
			return;
		keyDown = false;
		pedalSustained = true;
		for (int i = 0; i < NUM_MODULES; ++i)
			exciters[i].noteOff();
	}

	void ModularVoice::applyPedal(double lift)
	{
		for (int i = 0; i < NUM_MODULES; ++i)
			if (moduleHasNote[i] && bodies[i].pianoKey() >= 0 && (!moduleHeld[i] || pedalSustained))
				bodies[i].setExtraDamping(moduleDamper[i] * (1.0 - lift), dt);
	}

	bool ModularVoice::onBridge(int module, double lift) const
	{
		return active && !isFading() && moduleHasNote[module] &&
			   (moduleHeld[module] || bodies[module].pianoKey() < 0 || bodies[module].undamped() || lift > 0.0);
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

	void ModularVoice::updateLiveParams(const Model &m, double sr)
	{
		setTiming(sr);
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			if (m.modules[i].geom == GEOM_OFF)
			{
				exciters[i].stop();
				pendingAttack[i] = false;
			}
			rebuildBody(i, m);
		}
		controlCountdown = 0;
	}

	BodyModuleParams ModularVoice::moduleParams(int i, const Model &m) const
	{
		BodyModuleParams params = m.modules[i];
		if (moduleStrikeZone[i] >= 0.0)
			params.pos = PARAM_POSITION_MIN + moduleStrikeZone[i] * (PARAM_POSITION_MAX - PARAM_POSITION_MIN);
		if (m.noteMaps[i].pianoKeys && moduleHardnessAmount[i] >= 0.0)
			params.hardness *= std::clamp(moduleHardnessAmount[i], 0.0, 1.0);
		if (m.noteMaps[i].active && m.noteMaps[i].stringSet == Sitar)
			params.meend = meendPull;
		return params;
	}

	void ModularVoice::rebuildBody(int i, const Model &m)
	{
		bodies[i].setup(moduleParams(i, m), moduleF0[i], sampleRate, true, &m.noteMaps[i]);
		bodyStale[i] = false;
	}

	void ModularVoice::restoreBody(int i, const Model &m)
	{
		if (bodyStale[i])
			rebuildBody(i, m);
	}

	void ModularVoice::updateModulation(const Model &m, double transportPpq, double bpm)
	{
		const double elapsed = dt * LFO_CONTROL_INTERVAL_SAMPLES;

		for (int i = 0; i < NUM_MODULES; ++i)
		{
			if (m.modules[i].geom == GEOM_OFF && !snareBeds[i].isActive() && !gliding[i])
				continue;
			auto params = moduleParams(i, m);
			panOffset[i] = 0.0;

			// A gliding module changes body on its way.
			if (advanceGlide(i))
				bodyStale[i] = true;
			bool bodyChanged = false;
			if (params.keyboardEnabled)
			{
				LfoRouting::Settings slots;
				for (int slot = 0; slot < LFOS_PER_MODULE; ++slot)
					slots[slot] = params.lfoAt(slot);
				LfoRouting routing(slots);
				routing.advance(slots, lfos[i], elapsed, transportPpq, bpm);
				for (int target = LfoNone + 1; target < LfoRateBase; ++target)
					if (routing.active(target))
						bodyChanged |= applyLfoModulation(i, target, params, routing.amount(target));
			}
			// A sitar pull changes the wire's tension, like an LFO changes a knob.
			bodyChanged |= params.meend != bodies[i].meend();
			if (bodyChanged)
			{
				bodies[i].setup(params, moduleF0[i], sampleRate, true, &m.noteMaps[i]);
				bodyStale[i] = true;
			}
			else
				restoreBody(i, m);

			const auto context = excitation(i, params);
			if (pendingAttack[i])
			{
				pendingAttack[i] = false;
				exciters[i].noteOn(params.exciter, context);
				if (!moduleHeld[i] || pedalSustained)
					exciters[i].noteOff();
			}
			else
				exciters[i].update(context);
			if (drivesSnareUnit(params.geom) || snareBeds[i].isActive())
				snareBeds[i].configure(snareUnit(params), sampleRate);

			// Pan, keyboard position and modulation change together at the control rate.
			double pan = std::clamp(params.pan + panOffset[i], -1.0, 1.0);
			if (moduleHasNote[i])
			{
				const double direction = std::clamp(params.keySpread, -1.0, 1.0) * moduleKeyboardPosition[i];
				const double availablePan = direction < 0.0 ? pan + 1.0 : 1.0 - pan;
				pan += direction * availablePan;
			}
			PanLaw::gains(pan, panLeft[i], panRight[i]);
		}

		// Bodies may have been set up again (note, parameters, LFO): refresh the bridge springs.
		sympathy.configure(m.coupling, bodies);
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
		case LfoVowel:
		case LfoVowelAmount:
		case LfoCall:
		case LfoCallPitch:
		case LfoToot:
		case LfoNose:
			modParams.lips.modulate(target, lfoVal);
			return false;
		default:
			return false;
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

	StereoOutput ModularVoice::tick(const Model &m, double transportPpq, double bpm)
	{
		if (!active)
			return {0.0, 0.0};
		age += dt;

		if (controlCountdown <= 0)
		{
			updateModulation(m, transportPpq, bpm);
			controlCountdown = LFO_CONTROL_INTERVAL_SAMPLES;
		}
		--controlCountdown;

		double coupling[NUM_MODULES];
		sympathy.computeForces(bodies, coupling);

		double v[NUM_MODULES];
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			if (m.modules[i].geom == GEOM_OFF && !snareBeds[i].isActive())
			{
				v[i] = 0.0;
				continue;
			}
			const double excitationForce = exciters[i].next(exciters[i].needsDrivePoint() ? bodies[i].drivePoint(dt, exciters[i].usesHammer() ? coupling[i] : 0.0) : DrivePoint{});
			v[i] = bodies[i].tick(excitationForce, coupling[i], dt);
			// the snare unit under the body, driven by the air the body has just pushed
			if (snareBeds[i].isActive())
				v[i] += snareBeds[i].tick(bodies[i].volumeDisplacement(), dt);
			// Safety net: a module that diverges is silenced alone, before it reaches the others or the output.
			if (!(std::abs(v[i]) < MODULE_DIVERGENCE_LIMIT))
			{
				silenceModule(i);
				diverged = true;
				v[i] = 0.0;
			}
		}

		if (fadeStep > 0.0)
			fadeGain = std::max(0.0, fadeGain - fadeStep);

		StereoOutput out{0.0, 0.0};
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			double sig = lid[i].tick(v[i], m.noteMaps[i]) * m.modules[i].outMix * fadeGain;
			modOut[i] = sig; // The mono source that feeds room reflections stays unpanned by keyboard pitch.
			modOutL[i] = sig * panLeft[i];
			modOutR[i] = sig * panRight[i];

			out.left += modOutL[i];
			out.right += modOutR[i];
		}

		// A voice ends when it has faded out, or when nothing holds, drives or sounds in it any more.
		const bool silent = (std::fabs(out.left) + std::fabs(out.right)) < SILENCE_THRESHOLD;
		const bool canRetire = !anyModuleHeld() && age > SILENCE_MIN_AGE_SECONDS && !anyExciterActive();
		silenceTime = canRetire && silent ? silenceTime + dt : 0.0;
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
