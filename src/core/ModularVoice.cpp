// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/ModularVoice.h"
#include <algorithm>
#include <cmath>
#include <random>
#include "core/PanLaw.h"
#include "core/exciters/ContactModel.h"
#include "models/ExciterType.hpp"
#include "models/LfoTarget.hpp"

namespace instrument
{
	namespace
	{
		double noteFrequency(int midiNote)
		{
			return A4_FREQUENCY * std::pow(2.0, (midiNote - A4_MIDI_NOTE) / SEMITONES_PER_OCTAVE);
		}

		double scaled(double value, double lfoVal, double min, double max)
		{
			return std::clamp(value * (1.0 + lfoVal * LFO_RATIO_DEPTH), min, max);
		}

		double shifted(double value, double lfoVal, double depth, double min, double max)
		{
			return std::clamp(value + lfoVal * depth, min, max);
		}
	}

	ModularVoice::ModularVoice()
	{
		for (int i = 0; i < NUM_MODULES; ++i)
			lfos[i].seed(LFO_CHAOS_SEED + static_cast<unsigned>(i));
	}

	void ModularVoice::setTiming(double sr)
	{
		sampleRate = sr;
		dt = 1.0 / sr;
	}

	void ModularVoice::start(const Model &m, int n, double vel, double sr)
	{
		note = n;
		age = 0.0;
		active = true;
		held = true;
		setTiming(sr);
		velocity = vel;
		controlCountdown = 0;

		double f0 = noteFrequency(n);
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			moduleF0[i] = f0;
			bodies[i].setup(m.modules[i], f0, sr, false);
			strikes[i].stop();
			bowActiveSamples[i] = 0;
			activeExciterType[i] = 0;
			lfos[i].reset();
			lfoForce[i] = 0.0;
			panOffset[i] = 0.0;
			bodyModulated[i] = false;

			if (m.modules[i].geom != GEOM_OFF)
				strike(i, m.modules[i].force, m.modules[i].hardness, velocity);
		}
	}

	void ModularVoice::strike(int i, double force, double hardness, double vel)
	{
		strikes[i].trigger(force * vel * STRIKE_IMPULSE_SECONDS, ContactModel::contactTime(hardness, vel), dt);
	}

	void ModularVoice::updateLiveParams(const Model &m, double sr)
	{
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			bodies[i].setup(m.modules[i], moduleF0[i], sr, true);
			bodyModulated[i] = false;
		}
		controlCountdown = 0;
	}

	void ModularVoice::triggerModule(int moduleIdx, int exciterType, int noteNum, double vel, const Model &m, double sr)
	{
		if (moduleIdx < 0 || moduleIdx >= NUM_MODULES)
			return;

		active = true;
		held = true;
		age = 0.0;
		setTiming(sr);

		double f0 = noteFrequency(noteNum);
		moduleF0[moduleIdx] = f0;
		bodies[moduleIdx].setup(m.modules[moduleIdx], f0, sr, true);
		bodyModulated[moduleIdx] = false;
		controlCountdown = 0;

		activeExciterType[moduleIdx] = exciterType;
		const auto &mod = m.modules[moduleIdx];

		switch (exciterType)
		{
		case ExciterPluck:
			strike(moduleIdx, mod.force * PLUCK_GAIN / STRIKE_GAIN, 1.0, vel);
			break;
		case ExciterBow:
			bowActiveSamples[moduleIdx] = static_cast<int>(BOW_DURATION_SECONDS / dt);
			bowForce[moduleIdx] = mod.force * vel * BOW_GAIN;
			break;
		case ExciterBlow:
		case ExciterReed:
		case ExciterVoice:
			activeExciterType[moduleIdx] = ExciterBlow;
			bowActiveSamples[moduleIdx] = static_cast<int>(BLOW_DURATION_SECONDS / dt);
			bowForce[moduleIdx] = mod.force * vel * BLOW_GAIN;
			break;
		default:
			strike(moduleIdx, mod.force, mod.hardness, vel);
			break;
		}
	}

	void ModularVoice::release()
	{
		held = false;
	}

	double ModularVoice::computeSustainedExcitation(int i)
	{
		bowActiveSamples[i]--;

		switch (activeExciterType[i])
		{
		case ExciterBow:
		{
			double targetV = BOW_TARGET_VELOCITY;
			double curV = bodies[i].getFundamentalVelocity(dt);
			double dv = targetV - curV;
			return bowForce[i] * (dv / (BOW_FRICTION_SOFTNESS + std::fabs(dv))) * std::exp(-BOW_FRICTION_FALLOFF * dv * dv);
		}
		case ExciterBlow:
		{
			// Process-wide generator: replaced by per-instance exciters in CORE-5.
			static std::mt19937 noiseRng(BLOW_NOISE_SEED + i);
			std::uniform_real_distribution<double> noiseDist(-1.0, 1.0);
			return noiseDist(noiseRng) * bowForce[i] * BLOW_NOISE_GAIN;
		}
		default:
			return 0.0;
		}
	}

	void ModularVoice::restoreBody(int i, const Model &m)
	{
		if (!bodyModulated[i])
			return;
		bodies[i].setup(m.modules[i], moduleF0[i], sampleRate, true);
		bodyModulated[i] = false;
	}

	void ModularVoice::updateModulation(const Model &m)
	{
		const double elapsed = dt * LFO_CONTROL_INTERVAL_SAMPLES;

		for (int i = 0; i < NUM_MODULES; ++i)
		{
			lfoForce[i] = 0.0;
			panOffset[i] = 0.0;

			const auto &lfo = m.modules[i].lfo;
			if (!LfoGenerator::isActive(lfo))
			{
				restoreBody(i, m);
				continue;
			}

			applyLfoModulation(i, m, lfos[i].advance(lfo, elapsed));
		}

		// Bodies may have been set up again (note, parameters, LFO): refresh the bridge springs.
		sympathy.configure(m.coupling, bodies);
	}

	void ModularVoice::applyLfoModulation(int i, const Model &m, double lfoVal)
	{
		BodyModuleParams modParams = m.modules[i];

		switch (m.modules[i].lfo.target)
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
			restoreBody(i, m);
			panOffset[i] = lfoVal * LFO_PAN_DEPTH;
			return;
		case LfoForce:
			restoreBody(i, m);
			lfoForce[i] = lfoVal * modParams.force * velocity * LFO_RATIO_DEPTH;
			return;
		default:
			restoreBody(i, m);
			return;
		}

		bodies[i].setup(modParams, moduleF0[i], sampleRate, true);
		bodyModulated[i] = true;
	}

	double ModularVoice::tickBody(int i, double exciterForce, double couplingForce)
	{
		return bodies[i].tick(exciterForce, couplingForce, dt) * (held ? 1.0 : RELEASED_OUTPUT_GAIN);
	}

	StereoOutput ModularVoice::tick(const Model &m)
	{
		if (!active)
			return {0.0, 0.0};
		age += dt;

		if (controlCountdown <= 0)
		{
			updateModulation(m);
			controlCountdown = LFO_CONTROL_INTERVAL_SAMPLES;
		}
		--controlCountdown;

		double f_mod[NUM_MODULES] = {0.0, 0.0, 0.0, 0.0};

		for (int i = 0; i < NUM_MODULES; ++i)
		{
			f_mod[i] += strikes[i].next();

			if (bowActiveSamples[i] > 0)
				f_mod[i] += computeSustainedExcitation(i);

			f_mod[i] += lfoForce[i];
		}

		double coupling[NUM_MODULES];
		sympathy.computeForces(bodies, coupling);

		double v[NUM_MODULES];
		for (int i = 0; i < NUM_MODULES; ++i)
			v[i] = tickBody(i, f_mod[i], coupling[i]);

		StereoOutput out{0.0, 0.0};
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			double gainL, gainR;
			PanLaw::gains(m.modules[i].pan + panOffset[i], gainL, gainR);

			double sig = v[i] * m.modules[i].outMix;
			modOutL[i] = sig * gainL;
			modOutR[i] = sig * gainR;

			out.left += modOutL[i];
			out.right += modOutR[i];
		}

		if (age > MAX_VOICE_AGE_SECONDS || (!held && age > SILENCE_MIN_AGE_SECONDS && (std::fabs(out.left) + std::fabs(out.right)) < SILENCE_THRESHOLD))
			active = false;

		return out;
	}
}
