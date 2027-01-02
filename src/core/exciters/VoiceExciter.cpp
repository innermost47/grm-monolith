// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/exciters/VoiceExciter.h"
#include <algorithm>
#include <cmath>
#include <utility>
#include "core/player/BreathConstants.hpp"
#include "core/player/speech/Feeling.h"
#include "core/player/speech/Phrasing.h"
#include "core/player/Physiques.hpp"
#include "core/player/voice/VocalAnatomy.hpp"
#include "core/player/voice/SingerAirways.h"

namespace instrument
{
	namespace
	{
		constexpr double SLOWEST_HZ = 30.0; // of what a mouth sends out
		constexpr double LEAVING_SECONDS = 0.03; // for a singer to end a breath (estimate)
		constexpr double STILL_FLOW = 2e-7;		// m^3/s, a thousandth of a sung puff
		constexpr double SAME_FOLDS = 1e-4;
		constexpr double SETTLING = 10.0;	// time constants of that, until the air is still: -87 dB
		// Singers who see each other begin 57 ms apart on average (D'Amario et al., PLoS ONE 14, e0218162, 2019): so spreads each around the
		// beat, over the square root of pi. The faster the notes, the closer they keep. Whoever has the most air begins with the key.
		constexpr double TOGETHER_SECONDS = 0.05, LATEST_SECONDS = 0.15, LATEST_SHARE = 0.25; // of the note before; both limits are estimates

		// Muscles neither begin nor stop at once, and air flows as the root of its pressure: a straight ramp would throw it out in one sample.
		double pushed(double share) { return share * share * (3.0 - 2.0 * share); }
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
		// Whoever still sings begins the next note from where they are: their folds and the air of their mouth keep moving.
		const bool same = sounds() && !leaving && !coming && plan.style != vocal::Legacy && plan.style == c.vocal.style && who == c.singer && sampleRate == c.sampleRate;
		plan = c.vocal;
		who = c.singer;
		sampleRate = c.sampleRate;
		frequency = c.frequency;
		firmness = std::clamp(c.velocity, 0.0, 1.0);
		shutting = 0;
		if (same)
			goOn();
		else
		{
			presence = 1.0;
			leaving = coming = false;
			gather();
		}
		punch = vocal::BELLY_PUSH * c.vocal.belly * std::clamp(c.velocity, 0.0, 1.0);
		update(c);
		if (plan.style == vocal::Words && !coming)
			utterance.begin(mouth.says(), c.words, c.wordsLead, plan.manner.ready);
		envelope.start(attackTime(), plan.fade, c.sampleRate);
	}

	void VoiceExciter::utter(const Syllable &syllable, double lead)
	{
		if (speaker() == nullptr || coming)
			return;
		shutting = 0;
		utterance.begin(mouth.says(), syllable, lead, plan.manner.ready);
	}

	void VoiceExciter::noteOff()
	{
		if (speaker() != nullptr && !coming)
			shutting = static_cast<int>(utterance.finish(mouth.says(), plan.manner.endings) * sampleRate);
		if (shutting == 0)
			letGo();
	}

	void VoiceExciter::letGo()
	{
		envelope.release();
		for (auto &singer : singers)
			singer.let();
	}

	void VoiceExciter::goOn()
	{
		for (int v = 0; v < CHOIR_VOICES; ++v)
		{
			pitch[v].join(frequency, vibrato());
			singers[v].goOn();
		}
	}

	// The singers take their places.
	void VoiceExciter::gather()
	{
		// The folds begin from rest: the stream they cut sounds no more than any other steady one.
		steady -= previousFlow;
		steadyNose -= noseFlow;
		previousFlow = noseFlow = 0.0;
		scaleBefore = flowScale;
		large = plan.folds;
		heavy = plan.manner.weight;
		for (int v = 0; v < CHOIR_VOICES; ++v)
		{
			pitch[v].draw(drawn());
			pitch[v].start(v, frequency, vibrato(), sampleRate, plan.style == vocal::Words ? 0.0 : 1.0);
			singers[v].take(who, breath::FULL * (1.0 - vocal::CHOIR_BREATH_STAGGER * v), sampleRate);
			entering[v] = 0.0;
			late[v] = plan.style == vocal::Choir ? TOGETHER_SECONDS * beat(starts) : 0.0;
		}
		if (plan.style == vocal::Words)
		{
			mouth.start(who, sampleRate, *network);
			utterance.reset();
			utterance.begin(mouth.says(), {}, Utterance::AT_ONCE);
		}
		const auto fullest = std::max_element(singers, singers + section(), [](const Player &a, const Player &b) { return a.chest().air() < b.chest().air(); });
		std::iter_swap(late + (fullest - singers), std::min_element(late, late + section()));
		const double first = late[fullest - singers];
		for (int v = 0; v < CHOIR_VOICES; ++v)
			late[v] = std::clamp(late[v] - first, 0.0, std::min(LATEST_SECONDS, LATEST_SHARE * singers[v].chest().lasted()));
	}

	// Whoever is ready to speak has the breath there already.
	double VoiceExciter::attackTime() const { return VOICE_ATTACK_SECONDS * (plan.style == vocal::Words ? 1.0 - 0.7 * plan.manner.ready : 1.0); }

	// Throat singers hold a straight note.
	double VoiceExciter::vibrato() const
	{
		return plan.throat != vocal::ClearThroat || plan.style == vocal::Overtone ? 0.0 : plan.line.drawn ? plan.line.vibrato
			: plan.style == vocal::Choir ? VIBRATO_DEPTH_CENTS : vocal::SOLO_VIBRATO_CENTS;
	}

	// The softer a voice begins, the nearer to its note.
	PitchLine VoiceExciter::drawn() const
	{
		auto line = plan.line;
		line.scoop *= firmness;
		return line;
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
		const double hardness = std::clamp(c.hardness, 0.0, 1.0);
		closing = GLOTTAL_CLOSING_BREATHY + (GLOTTAL_CLOSING_PRESSED - GLOTTAL_CLOSING_BREATHY) * hardness;
		const bool changed = plan.style != c.vocal.style || who != c.singer;
		// Those who sing end their breath, the next ones take the mouth once nothing moves in it, then begin.
		const bool relay = changed && !coming && plan.style != vocal::Legacy && c.vocal.style != vocal::Legacy;
		leaving = relay && (presence > 0.0 || stirs());
		if (relay && !leaving)
		{
			coming = true;
			who = c.singer;
			return;
		}
		envelope.fadeIn(c.vocal.fade, sampleRate);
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
		if (std::exchange(coming, false) || (changed && !leaving))
			gather();
		flowScale = plan.weight * (drivenByFlow ? c.modalMass * vocal::FLOW_COUPLING * vocal::LIP_COUPLING * vocal::PRESSURE_LEVEL : drive * sampleRate / (vocal::TYPICAL_FLOW * frequency));
		if (const double before = std::exchange(scaleBefore, 0.0); before > 0.0 && flowScale > 0.0) // what is left of the stream before sounds as it did
		{
			steady *= before / flowScale;
			steadyNose *= before / flowScale;
		}
		const bool growl = plan.throat == vocal::Kargyraa;
		const double soft = growl ? vocal::GROWL_BREATH_SOFT : vocal::BREATH_SOFT, loud = growl ? vocal::GROWL_BREATH_LOUD : vocal::BREATH_LOUD;
		const double effort = (soft + (loud - soft) * (c.sungEffort < 0.0 ? c.effort() : c.sungEffort)) * c.sungBreath * (plan.style == vocal::Overtone && !growl ? vocal::OVERTONE_BREATH : 1.0);
		const double smaller = physique::smaller(who) * large;
		const double gap = smaller * vocal::GAP_BREATHY * std::pow(vocal::GAP_PRESSED / vocal::GAP_BREATHY, hardness);
		const auto &squeeze = (plan.style == vocal::Words ? vocal::WORDS_SQUEEZES : vocal::SQUEEZES)[plan.throat];
		for (int v = 0; v < section(); ++v)
		{
			pitch[v].draw(drawn());
			pitch[v].aim(frequency);
			stretched[v] = pitch[v].muscles();
			singers[v].breathe(c.breathing, c.bars, false);
			singers[v].lean(punch);
			if (plan.style == vocal::Words)
			{
				// A consonant or a change of key can interrupt the sound without ending the breath.
				if (singers[v].chest().inhaling() || !envelope.isActive())
					pitch[v].inhale();
				const auto felt = Feeling::of(plan.feeling);
				const double ending = plan.phrasing * Phrasing::ending(c.bars), last = std::exp2(Phrasing::OPENS * ending);
				auto organs = c.organs;
				organs.larynx = std::clamp(organs.larynx + felt.larynx, 0.0, 1.0);
				pitch[v].swing(felt.vibrato * vibrato());
				mouth.says().hold(organs, felt.jaw);
				mouth.speaks(plan.manner);
				mouth.madeOf(plan.flesh);
				singers[v].lean(punch + plan.phrasing * (Phrasing::hand(c.bars) + Phrasing::swell(pitch[v].sung())));
				singers[v].say(mouth, {stretched[v], std::pow(gap / (smaller * vocal::GAP_EASY), vocal::GAP_PARTS) * felt.gap * last, plan.leak + felt.leak, large, felt.unlike, squeeze.rate, squeeze.apart * smaller, felt.rim, felt.rimmed * smaller, 1.0, std::exp2(vocal::HEAVIEST * (2.0 * heavy - 1.0))},
					(effort + std::max(0.0, loud - effort) * felt.effort) * felt.breath * (1.0 - Phrasing::FALLS * ending), c.tractLength);
				continue;
			}
			singers[v].shape(c.mouth, c.velum);
			singers[v].sing(stretched[v], effort, gap, plan.leak, large);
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
		if (shutting > 0 && --shutting == 0)
			letGo();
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
		return std::any_of(singers, singers + section(), [](const Player &singer) { return singer.chest().byTheNose(); });
	}

	bool VoiceExciter::stirs() const { return drivenByFlow && std::abs(previousFlow - steady) > STILL_FLOW; }

	double VoiceExciter::sing(double support)
	{
		presence = leaving || coming ? std::max(0.0, presence - 1.0 / (LEAVING_SECONDS * sampleRate)) : std::min(1.0, presence + 1.0 / (VOICE_ATTACK_SECONDS * sampleRate));
		support *= presence;
		punch -= punch / (vocal::BELLY_SECONDS * sampleRate);
		if (large != plan.folds)
			large = std::abs(large / plan.folds - 1.0) < SAME_FOLDS ? plan.folds : large + (plan.folds - large) / (vocal::FOLDS_SECONDS * sampleRate);
		heavy = std::abs(heavy - plan.manner.weight) < SAME_FOLDS ? plan.manner.weight : heavy + (plan.manner.weight - heavy) / (vocal::FOLDS_SECONDS * sampleRate);
		if (plan.style == vocal::Words)
			return speak(support);
		const bool choir = plan.style == vocal::Choir;
		double flow = 0.0;
		for (int v = 0; v < section(); ++v)
		{
			if (late[v] > 0.0)
				late[v] -= 1.0 / sampleRate;
			else
				entering[v] = std::min(1.0, entering[v] + 1.0 / (VOICE_ATTACK_SECONDS * sampleRate));
			flow += singers[v].sung(pitch[v].next() / stretched[v] * (choir ? detune[v] : 1.0), pushed(std::min(support, entering[v])));
		}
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

	double VoiceExciter::speak(double support)
	{
		entering[0] = std::min(1.0, entering[0] + 1.0 / (attackTime() * sampleRate));
		const double heard = plan.weight * singers[0].said(mouth, pitch[0].next() / stretched[0], pushed(std::min(support, entering[0])));
		const double flow = mouth.flow();
		previousFlow = flow;
		if (!drivenByFlow) // a body is pushed by what leaves the lips: how fast their flow changes is what makes that pressure
			return flowScale * heard * 4.0 * PI / (anatomy::AIR_DENSITY * sampleRate);
		steady += 2.0 * PI * SLOWEST_HZ / sampleRate * (flow - steady);
		fromNose = heard / vocal::WORDS_DISTANCE;
		return flowScale * (flow - steady);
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
