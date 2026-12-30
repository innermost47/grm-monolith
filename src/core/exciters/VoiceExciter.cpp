// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/exciters/VoiceExciter.h"
#include <algorithm>
#include <cmath>
#include <utility>
#include "core/player/BreathConstants.hpp"
#include "core/player/Physiques.hpp"
#include "core/player/voice/SingerAirways.h"

namespace instrument
{
	namespace
	{
		constexpr double SLOWEST_HZ = 30.0; // of what a mouth sends out
		constexpr double LEAVING_SECONDS = 0.03; // for a singer to end a breath (estimate)
		constexpr double SETTLING = 10.0;	// time constants of that, until the air is still: -87 dB
	}

	VoiceExciter::VoiceExciter()
		: singers{Player(EXCITER_NOISE_SEED), Player(EXCITER_NOISE_SEED + 2), Player(EXCITER_NOISE_SEED + 3)}, rng(EXCITER_NOISE_SEED + 1)
	{
		static_assert(CHOIR_VOICES == 3);
		SingerAirways::get(); // solved here, never on the audio thread
	}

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
		plan = c.vocal;
		who = c.singer;
		presence = 1.0;
		leaving = false;
		sampleRate = c.sampleRate;
		frequency = c.frequency;
		gather();
		update(c);
		envelope.start(VOICE_ATTACK_SECONDS, VOICE_RELEASE_SECONDS, c.sampleRate);
	}

	// The singers take their places, or begin another note.
	void VoiceExciter::gather()
	{
		// The folds begin from rest: the stream they cut sounds no more than any other steady one.
		steady -= previousFlow;
		steadyNose -= noseFlow;
		previousFlow = noseFlow = 0.0;
		scaleBefore = flowScale;
		// Throat singers hold a straight note.
		const double vibrato = plan.throat != vocal::ClearThroat || plan.style == vocal::Overtone ? 0.0
			: plan.style == vocal::Choir ? VIBRATO_DEPTH_CENTS : vocal::SOLO_VIBRATO_CENTS;
		for (int v = 0; v < CHOIR_VOICES; ++v)
		{
			pitch[v].start(v, frequency, vibrato, sampleRate);
			singers[v].take(who, breath::FULL * (1.0 - vocal::CHOIR_BREATH_STAGGER * v), sampleRate);
		}
	}

	void VoiceExciter::still()
	{
		previousFlow = noseFlow = steady = steadyNose = 0.0;
		settling = 0;
	}

	void VoiceExciter::update(const ExcitationContext &c)
	{
		frequency = c.frequency;
		sampleRate = c.sampleRate;
		drivenByFlow = c.drivenByFlow;
		intoNose = c.breathing == CircularBreath;
		const double hardness = std::clamp(c.hardness, 0.0, 1.0);
		closing = GLOTTAL_CLOSING_BREATHY + (GLOTTAL_CLOSING_PRESSED - GLOTTAL_CLOSING_BREATHY) * hardness;
		const bool changed = plan.style != c.vocal.style || who != c.singer;
		leaving = changed && presence > 0.0 && plan.style != vocal::Legacy && c.vocal.style != vocal::Legacy;
		if (leaving)
		{
			plan.throat = c.vocal.throat;
			plan.leak = c.vocal.leak;
		}
		else
		{
			plan = c.vocal;
			who = c.singer;
		}
		drive = c.targetVelocity() * c.resistance() * VOICE_DRIVE_GAIN;
		if (plan.style == vocal::Legacy)
		{
			if (changed)
				previousFlow = 0.0;
			return;
		}
		if (changed && !leaving)
			gather();
		flowScale = plan.weight * (drivenByFlow ? c.modalMass * vocal::FLOW_COUPLING * vocal::LIP_COUPLING * vocal::PRESSURE_LEVEL : drive * sampleRate / (vocal::TYPICAL_FLOW * frequency));
		if (const double before = std::exchange(scaleBefore, 0.0); before > 0.0 && flowScale > 0.0) // what is left of the stream before sounds as it did
		{
			steady *= before / flowScale;
			steadyNose *= before / flowScale;
		}
		const bool growl = plan.throat == vocal::Kargyraa;
		const double soft = growl ? vocal::GROWL_BREATH_SOFT : vocal::BREATH_SOFT, loud = growl ? vocal::GROWL_BREATH_LOUD : vocal::BREATH_LOUD;
		const double effort = (soft + (loud - soft) * c.effort()) * (plan.style == vocal::Overtone && !growl ? vocal::OVERTONE_BREATH : 1.0);
		const double smaller = physique::smaller(who);
		const double gap = smaller * vocal::GAP_BREATHY * std::pow(vocal::GAP_PRESSED / vocal::GAP_BREATHY, hardness);
		const auto &squeeze = vocal::SQUEEZES[plan.throat];
		for (int v = 0; v < section(); ++v)
		{
			pitch[v].aim(frequency);
			singers[v].breathe(c.breathing, c.bars, false);
			singers[v].shape(c.mouth, c.velum);
			singers[v].sing(frequency, effort, gap, plan.leak);
			singers[v].constrict(squeeze.rate, squeeze.apart * smaller);
		}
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
		throughNose = fromNose = 0.0;
		if (gain > 0.0)
			settling = plan.style == vocal::Legacy ? 0 : static_cast<int>(SETTLING * sampleRate / (2.0 * PI * SLOWEST_HZ));
		else if (settling > 0)
			--settling;
		if (gain <= 0.0 && settling == 0)
		{
			still();
			for (auto &singer : singers)
				singer.rest();
			return 0.0;
		}
		if (plan.style != vocal::Legacy)
			return sing(gain);
		vibratoPhase += VIBRATO_RATE_HZ / sampleRate;
		vibratoPhase -= std::floor(vibratoPhase);
		const double vibrato = std::pow(2.0, VIBRATO_DEPTH_CENTS / CENTS_PER_OCTAVE * std::sin(2.0 * PI * vibratoPhase));
		return gain * drive * legacyPulse(vibrato);
	}

	bool VoiceExciter::sniffing() const
	{
		return intoNose && std::any_of(singers, singers + section(), [](const Player &singer) { return singer.chest().inhaling(); });
	}

	double VoiceExciter::sing(double support)
	{
		presence = leaving ? std::max(0.0, presence - 1.0 / (LEAVING_SECONDS * sampleRate)) : std::min(1.0, presence + 1.0 / (VOICE_ATTACK_SECONDS * sampleRate));
		support *= presence;
		const bool choir = plan.style == vocal::Choir;
		double flow = 0.0;
		for (int v = 0; v < section(); ++v)
			flow += singers[v].sung(pitch[v].next() / frequency * (choir ? detune[v] : 1.0), support);
		if (drivenByFlow)
		{
			for (int v = 0; v < section(); ++v)
			{
				throughNose += singers[v].head().nasalFlow();
				fromNose += plan.weight * singers[v].head().nasalSound();
			}
			// A steady stream makes no sound: left in, it would ring whenever the mouth moves around it.
			const double follow = 2.0 * PI * SLOWEST_HZ / sampleRate;
			steady += follow * (flow - steady);
			steadyNose += follow * (throughNose - steadyNose);
			previousFlow = flow;
			noseFlow = throughNose;
			throughNose = flowScale * (throughNose - steadyNose);
			return flowScale * (flow - steady);
		}
		const double change = flow - previousFlow;
		previousFlow = flow;
		return flowScale * change;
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
}
