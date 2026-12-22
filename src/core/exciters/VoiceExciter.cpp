// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/exciters/VoiceExciter.h"
#include "core/VocalSolver.h"
#include "core/topologies/VocalTractTopology.h"
#include <algorithm>
#include <cmath>

namespace instrument
{
	VoiceExciter::VoiceExciter() : rng(EXCITER_NOISE_SEED + 1) {}

	void VoiceExciter::noteOn(const ExcitationContext &c)
	{
		for (int v = 0; v < CHOIR_VOICES; ++v)
		{
			phase[v] = static_cast<double>(v) / CHOIR_VOICES;
			jitterScale[v] = strength[v] = 1.0;
			skipped[v] = v % 2 != 0; // the section does not growl in step
			grain[v] = 1.0;
			// Spread the section evenly across +/- CHOIR_SPREAD_CENTS.
			const double spread = CHOIR_VOICES > 1 ? (2.0 * v / (CHOIR_VOICES - 1) - 1.0) : 0.0;
			detune[v] = std::pow(2.0, spread * CHOIR_SPREAD_CENTS / CENTS_PER_OCTAVE);
		}
		vibratoPhase = 0.0;
		previousFlow = 0.0;
		prime = true;
		integrated = 0.0;
		update(c);
		// Throat singers hold a straight note.
		const double vibrato = plan.throat != vocal::ClearThroat ? 0.0 : plan.style == vocal::Choir ? VIBRATO_DEPTH_CENTS : vocal::SOLO_VIBRATO_CENTS;
		for (int v = 0; v < CHOIR_VOICES; ++v)
			pitch[v].start(v, frequency, vibrato, sampleRate);
		envelope.start(VOICE_ATTACK_SECONDS, VOICE_RELEASE_SECONDS, c.sampleRate);
	}

	void VoiceExciter::update(const ExcitationContext &c)
	{
		frequency = c.frequency;
		sampleRate = c.sampleRate;
		for (auto &p : pitch)
			p.aim(frequency);
		drivenByFlow = c.drivenByFlow;
		flowKeep = std::exp(-2.0 * PI * vocal::FLOW_LEAK_HZ / sampleRate);
		flowStep = 2.0 * PI * vocal::FLOW_REFERENCE_HZ / sampleRate;
		closing = GLOTTAL_CLOSING_BREATHY + (GLOTTAL_CLOSING_PRESSED - GLOTTAL_CLOSING_BREATHY) * std::clamp(c.hardness, 0.0, 1.0);
		if (plan.style != c.vocal.style)
		{
			previousFlow = 0.0;
			prime = true;
		}
		plan = c.vocal;
		squeeze = plan.throat == vocal::ClearThroat ? 0.0
			: vocal::THROAT_RELAXED + (vocal::THROAT_TIGHT - vocal::THROAT_RELAXED) * std::clamp(c.hardness, 0.0, 1.0);
		aspiration = VocalSolver::aspiration(plan, closing);
		// A sung tract is a filter, not a load: the singer gives the same flow whatever it resonates or loses.
		const double resistance = drivenByFlow ? 2.0 * PI * VocalTractTopology::bandwidthHz(vocal::FLOW_REFERENCE_HZ) * c.modalMass : c.resistance();
		drive = c.targetVelocity() * resistance * VOICE_DRIVE_GAIN;
	}

	// Rosenberg pulse over one period: raised-cosine opening, quarter-cosine closing, then closed.
	double VoiceExciter::glottalFlow(double p, double closing)
	{
		if (p < GLOTTAL_OPENING)
			return 0.5 * (1.0 - std::cos(PI * p / GLOTTAL_OPENING));
		if (p < GLOTTAL_OPENING + closing)
			return std::cos(0.5 * PI * (p - GLOTTAL_OPENING) / closing);
		return 0.0;
	}

	double VoiceExciter::next(const DrivePoint &)
	{
		const double gain = envelope.next();
		if (gain <= 0.0)
			return 0.0;

		vibratoPhase += VIBRATO_RATE_HZ / sampleRate;
		vibratoPhase -= std::floor(vibratoPhase);
		if (plan.style == vocal::Legacy)
		{
			const double vibrato = std::pow(2.0, VIBRATO_DEPTH_CENTS / CENTS_PER_OCTAVE * std::sin(2.0 * PI * vibratoPhase));
			return gain * drive * legacyPulse(vibrato);
		}
		const double pulse = gain * drive * sungPulse();
		if (!drivenByFlow)
			return pulse;
		integrated = flowKeep * integrated + flowStep * pulse;
		return integrated;
	}

	// Retain the former operation and RNG order for saved sounds.
	double VoiceExciter::legacyPulse(double vibrato)
	{
		double flow = 0.0;
		for (int v = 0; v < CHOIR_VOICES; ++v)
		{
			const double jitter = 1.0 + GLOTTAL_JITTER * noise(rng);
			phase[v] += frequency * detune[v] * vibrato * jitter / sampleRate;
			phase[v] -= std::floor(phase[v]);
			flow += glottalFlow(phase[v], closing);
		}
		flow = flow / CHOIR_VOICES + ASPIRATION_NOISE * noise(rng);

		// The vocal tract is driven by the flow derivative (lip radiation).
		const double derivative = (flow - previousFlow) * sampleRate / frequency;
		previousFlow = flow;
		return derivative;
	}

	void VoiceExciter::closeThroat(int v)
	{
		skipped[v] = !skipped[v];
		if (plan.throat != vocal::Kargyraa || !skipped[v])
			grain[v] = 1.0 + vocal::THROAT_GRAIN * noise(grainRng);
	}

	// Closed as the glottis is widest open: at every pulse, or at every other one. A change of grain comes between
	// two closures, where the folds hold nothing back.
	double VoiceExciter::throatOpening(int v) const
	{
		if (squeeze <= 0.0)
			return 1.0;
		const bool growl = plan.throat == vocal::Kargyraa;
		const double turn = growl ? 0.5 * (phase[v] + (skipped[v] ? 1.0 : 0.0) - GLOTTAL_OPENING) : phase[v] - GLOTTAL_OPENING;
		const double closure = std::pow(0.5 * (1.0 + std::cos(2.0 * PI * turn)), growl ? vocal::KARGYRAA_SHARPNESS : vocal::SQUEEZED_SHARPNESS);
		return 1.0 - std::min(squeeze * grain[v], 1.0) * closure;
	}

	double VoiceExciter::sungPulse()
	{
		const bool choir = plan.style == vocal::Choir;
		const bool human = humanPitch();
		const int section = choir ? CHOIR_VOICES : 1;
		double flow = 0.0;
		double air = 0.0;
		for (int v = 0; v < section; ++v)
		{
			double hertz = human ? pitch[v].next() * jitterScale[v] : frequency;
			if (choir)
				hertz *= detune[v];
			phase[v] += hertz / sampleRate;
			if (phase[v] >= 1.0)
			{
				phase[v] -= std::floor(phase[v]);
				if (squeeze > 0.0)
					closeThroat(v);
				// Period jitter is a cycle-to-cycle perturbation.
				if (human)
				{
					jitterScale[v] = 1.0 + GLOTTAL_JITTER * noise(rng);
					strength[v] = 1.0 + vocal::SHIMMER * noise(rng);
				}
			}
			const double pulse = glottalFlow(phase[v], closing) * throatOpening(v) * strength[v];
			flow += pulse;
			if (aspiration > 0.0)
				air += pulse * noise(airRng);
		}
		// Differentiate the periodic flow only. Air is already a source of
		// pressure fluctuations and shares the tract after the sum.
		const double derivative = prime ? 0.0 : (flow - previousFlow) * sampleRate / frequency;
		prime = false;
		previousFlow = flow;
		return plan.weight * (derivative + aspiration * air);
	}
}
