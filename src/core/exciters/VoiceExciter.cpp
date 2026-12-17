// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/exciters/VoiceExciter.h"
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
			// Spread the section evenly across +/- CHOIR_SPREAD_CENTS.
			const double spread = CHOIR_VOICES > 1 ? (2.0 * v / (CHOIR_VOICES - 1) - 1.0) : 0.0;
			detune[v] = std::pow(2.0, spread * CHOIR_SPREAD_CENTS / CENTS_PER_OCTAVE);
		}
		vibratoPhase = 0.0;
		previousFlow = 0.0;
		update(c);
		envelope.start(VOICE_ATTACK_SECONDS, VOICE_RELEASE_SECONDS, c.sampleRate);
	}

	void VoiceExciter::update(const ExcitationContext &c)
	{
		frequency = c.frequency;
		sampleRate = c.sampleRate;
		closing = GLOTTAL_CLOSING_BREATHY + (GLOTTAL_CLOSING_PRESSED - GLOTTAL_CLOSING_BREATHY) * std::clamp(c.hardness, 0.0, 1.0);
		// The flow derivative of one period sums to zero; its peak is about pi / closing times the flow.
		drive = c.targetVelocity() * c.resistance() * VOICE_DRIVE_GAIN;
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
		const double vibrato = std::pow(2.0, VIBRATO_DEPTH_CENTS / CENTS_PER_OCTAVE * std::sin(2.0 * PI * vibratoPhase));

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
		return gain * drive * derivative;
	}
}
