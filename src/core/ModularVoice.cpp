// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/ModularVoice.h"
#include <algorithm>
#include <cmath>
#include <random>
#include "core/PanLaw.h"
#include "models/ExciterType.hpp"

namespace instrument
{
	namespace
	{
		double noteFrequency(int midiNote)
		{
			return A4_FREQUENCY * std::pow(2.0, (midiNote - A4_MIDI_NOTE) / SEMITONES_PER_OCTAVE);
		}

		enum LfoTarget
		{
			LfoNone = 0,
			LfoTension,
			LfoLoss,
			LfoShapeZ,
			LfoPickup,
			LfoPitch,
			LfoBodySize,
			LfoShapeX,
			LfoShapeY,
			LfoInPosition,
			LfoPan,
			LfoStrikeForce
		};
	}

	void ModularVoice::start(const Model &m, int n, double vel, double sr)
	{
		note = n;
		age = 0.0;
		active = true;
		held = true;
		dt = 1.0 / sr;
		velocity = vel;

		double f0 = noteFrequency(n);
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			moduleF0[i] = f0;
			bodies[i].setup(m.modules[i], f0, sr, false);
			strikeForces[i] = 0.0;
			bowActiveSamples[i] = 0;
			activeExciterType[i] = 0;
			lfos[i].reset();

			if (m.modules[i].geom != GEOM_OFF)
				strikeForces[i] = m.modules[i].strike_f * velocity * STRIKE_GAIN;
		}
	}

	void ModularVoice::updateLiveParams(const Model &m, double sr)
	{
		for (int i = 0; i < NUM_MODULES; ++i)
			bodies[i].setup(m.modules[i], moduleF0[i], sr, true);
	}

	void ModularVoice::triggerModule(int moduleIdx, int exciterType, int noteNum, double vel, const Model &m, double sr)
	{
		if (moduleIdx < 0 || moduleIdx >= NUM_MODULES)
			return;

		active = true;
		held = true;
		age = 0.0;
		dt = 1.0 / sr;

		double f0 = noteFrequency(noteNum);
		moduleF0[moduleIdx] = f0;
		bodies[moduleIdx].setup(m.modules[moduleIdx], f0, sr, true);

		activeExciterType[moduleIdx] = exciterType;
		const auto &mod = m.modules[moduleIdx];

		switch (exciterType)
		{
		case ExciterStrike:
			strikeForces[moduleIdx] += mod.strike_f * vel * STRIKE_GAIN;
			break;
		case ExciterPluck:
			strikeForces[moduleIdx] += mod.pluck_f * vel * PLUCK_GAIN;
			break;
		case ExciterBow:
			bowActiveSamples[moduleIdx] = static_cast<int>(BOW_DURATION_SECONDS / dt);
			bowForce[moduleIdx] = mod.bow_f * vel * BOW_GAIN;
			break;
		case ExciterBlow:
			bowActiveSamples[moduleIdx] = static_cast<int>(BLOW_DURATION_SECONDS / dt);
			bowForce[moduleIdx] = mod.blow_f * vel * BLOW_GAIN;
			break;
		case ExciterBreak:
			strikeForces[moduleIdx] += mod.break_f * vel * BREAK_STRIKE_GAIN;
			bowActiveSamples[moduleIdx] = static_cast<int>(BREAK_DURATION_SECONDS / dt);
			bowForce[moduleIdx] = mod.break_f * vel * BREAK_GAIN;
			break;
		default:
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
			static std::mt19937 noiseRng(BLOW_NOISE_SEED + i);
			std::uniform_real_distribution<double> noiseDist(-1.0, 1.0);
			return noiseDist(noiseRng) * bowForce[i] * BLOW_NOISE_GAIN;
		}
		case ExciterBreak:
		{
			static std::mt19937 breakRng(BREAK_NOISE_SEED + i);
			std::uniform_real_distribution<double> bDist(-1.0, 1.0);
			return bDist(breakRng) * bowForce[i] * std::exp(-(BREAK_DURATION_SECONDS - bowActiveSamples[i] * dt) * BREAK_SNAP_DECAY);
		}
		default:
			return 0.0;
		}
	}

	void ModularVoice::applyLfoModulation(int i, const Model &m, double lfoVal, double f_mod[])
	{
		bool needsResonatorUpdate = true;
		BodyModuleParams modParams = m.modules[i];

		switch (m.modules[i].lfo.target)
		{
		case LfoTension:
			modParams.tension = std::clamp(modParams.tension * (1.0 + lfoVal * LFO_TENSION_DEPTH), PARAM_TENSION_MIN, PARAM_TENSION_MAX);
			break;
		case LfoLoss:
			modParams.loss = std::clamp(modParams.loss * (1.0 + lfoVal), PARAM_LOSS_MIN, PARAM_LOSS_MAX);
			break;
		case LfoShapeZ:
			modParams.shape_z = std::clamp(modParams.shape_z + lfoVal * LFO_SHAPE_DEPTH, PARAM_SHAPE_Z_MIN, PARAM_SHAPE_Z_MAX);
			break;
		case LfoPickup:
			modParams.pickup = std::clamp(modParams.pickup + lfoVal * LFO_POSITION_DEPTH, PARAM_POSITION_MIN, PARAM_POSITION_MAX);
			break;
		case LfoPitch:
			modParams.pitchOffset = std::clamp(modParams.pitchOffset + lfoVal * LFO_PITCH_DEPTH_SEMITONES, PARAM_PITCH_MIN, PARAM_PITCH_MAX);
			break;
		case LfoBodySize:
			modParams.body_size = std::clamp(modParams.body_size * (1.0 + lfoVal * LFO_BODY_SIZE_DEPTH), PARAM_BODY_SIZE_MIN, PARAM_BODY_SIZE_MAX);
			break;
		case LfoShapeX:
			modParams.shape_x = std::clamp(modParams.shape_x + lfoVal * LFO_SHAPE_DEPTH, PARAM_SHAPE_XY_MIN, PARAM_SHAPE_XY_MAX);
			break;
		case LfoShapeY:
			modParams.shape_y = std::clamp(modParams.shape_y + lfoVal * LFO_SHAPE_DEPTH, PARAM_SHAPE_XY_MIN, PARAM_SHAPE_XY_MAX);
			break;
		case LfoInPosition:
			modParams.pos = std::clamp(modParams.pos + lfoVal * LFO_POSITION_DEPTH, PARAM_POSITION_MIN, PARAM_POSITION_MAX);
			break;
		case LfoPan:
			// Known audit bug (fixed in CORE-2): the modulated pan is never read by the output stage.
			modParams.pan = std::clamp(modParams.pan + lfoVal * LFO_PAN_DEPTH, PARAM_PAN_MIN, PARAM_PAN_MAX);
			needsResonatorUpdate = false;
			break;
		case LfoStrikeForce:
			f_mod[i] += lfoVal * modParams.strike_f * velocity * LFO_STRIKE_DEPTH;
			needsResonatorUpdate = false;
			break;
		default:
			needsResonatorUpdate = false;
			break;
		}

		if (needsResonatorUpdate)
			bodies[i].setup(modParams, moduleF0[i], 1.0 / dt, true);
	}

	double ModularVoice::tickBody(int i, double force)
	{
		return bodies[i].tick(force, dt) * (held ? 1.0 : RELEASED_OUTPUT_GAIN);
	}

	StereoOutput ModularVoice::tick(const Model &m)
	{
		if (!active)
			return {0.0, 0.0};
		age += dt;

		double f_mod[NUM_MODULES] = {0.0, 0.0, 0.0, 0.0};

		for (int i = 0; i < NUM_MODULES; ++i)
		{
			f_mod[i] += strikeForces[i];
			strikeForces[i] *= STRIKE_FORCE_DECAY;

			if (bowActiveSamples[i] > 0)
				f_mod[i] += computeSustainedExcitation(i);

			double lfoVal = lfos[i].tick(m.modules[i].lfo, dt);
			if (m.modules[i].lfo.target != LfoNone && std::abs(lfoVal) > LFO_MIN_OUTPUT)
				applyLfoModulation(i, m, lfoVal, f_mod);
		}

		double v[NUM_MODULES] = {0.0, 0.0, 0.0, 0.0};

		v[0] = tickBody(0, f_mod[0]);

		f_mod[1] += v[0] * m.coupling.c12 * COUPLING_GAIN;
		v[1] = tickBody(1, f_mod[1]);

		f_mod[2] += v[1] * m.coupling.c23 * COUPLING_GAIN + v[0] * m.coupling.c13 * COUPLING_GAIN;
		v[2] = tickBody(2, f_mod[2]);

		f_mod[3] += v[2] * m.coupling.c34 * COUPLING_GAIN;
		v[3] = tickBody(3, f_mod[3]);

		StereoOutput out{0.0, 0.0};
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			double gainL, gainR;
			PanLaw::gains(m.modules[i].pan, gainL, gainR);

			double sig = v[i] * m.modules[i].outMix * m.modules[i].autoGain;
			modOut[i] = sig;

			out.left += sig * gainL;
			out.right += sig * gainR;
		}

		if (age > MAX_VOICE_AGE_SECONDS || (!held && age > SILENCE_MIN_AGE_SECONDS && (std::fabs(out.left) + std::fabs(out.right)) < SILENCE_THRESHOLD))
			active = false;

		return out;
	}
}
