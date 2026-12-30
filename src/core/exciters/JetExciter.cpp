// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/exciters/JetExciter.h"
#include <algorithm>
#include <cmath>
#include "core/player/BreathConstants.hpp"
#include <iterator>
#include "core/winds/BreathKnobs.hpp"
#include "core/winds/FluteConstants.hpp"

namespace instrument
{
	JetExciter::JetExciter() : rng(EXCITER_NOISE_SEED) {}

	void JetExciter::noteOn(const ExcitationContext &c)
	{
		player.take(c.singer, breath::FULL, c.sampleRate);
		std::fill(std::begin(history), std::end(history), 0.0f);
		turn = 0.0;
		since = played = 0;
		glide = 1.0 - std::exp(-1.0 / (flutes::BREATH_GLIDE * c.sampleRate));
		made = c.jet;
		update(c);
		lead = leadGoal;
		late = 0.0;
		catchUp = std::exp(-1.0 / (flutes::LIPS_FOLLOW * c.sampleRate));
		loud = loudGoal;
		coloured = listened[0] = listened[1] = centring = 0.0;
		centringStep = 1.0 / (flutes::CENTRING_SECONDS * c.sampleRate);
		chiff = c.flute ? c.jet.chiff : 0.0;
		chiffDecay = std::exp(-1.0 / (flutes::CHIFF_SECONDS * c.sampleRate));
		kick = c.flute ? flutes::PUFF : 0.0;
		kickDecay = std::exp(-2.0 * c.frequency / c.sampleRate);
		envelope.start(c.flute ? c.jet.attack : JET_ATTACK_SECONDS, JET_RELEASE_SECONDS, c.sampleRate);
	}

	void JetExciter::update(const ExcitationContext &c)
	{
		// Up to half hardness the jet speaks the fundamental; above it the player overblows towards the octave.
		const double overblow = std::clamp(2.0 * c.hardness - 1.0, 0.0, 1.0);
		const double was = delaySamples;
		const double periods = JET_DELAY_PERIODS_LOW + (JET_DELAY_PERIODS_HIGH - JET_DELAY_PERIODS_LOW) * overblow;
		delaySamples = std::clamp(static_cast<int>(periods * c.sampleRate / c.frequency), 1, JET_MAX_DELAY_SAMPLES - 1);
		velocityScale = std::max(c.targetVelocity(), 1e-12);
		drive = velocityScale * c.resistance() * JET_LOOP_GAIN;
		edge = noiseGain = 1.0;
		offset = swing = noiseKeep = listenKeep = 0.0;
		listenGain = 1.0;
		turbulence = JET_NOISE;
		blownByMouth = c.flute; // an organ pipe has bellows
		leadGoal = 0.0;
		loudGoal = 1.0;
		if (!blownByMouth)
			return;
		const double share = 1.0 - std::exp(-since / (flutes::KNOB_GLIDE * c.sampleRate));
		for (const auto &knob : flutes::JET)
		{
			auto &at = made.*knob.value;
			const double left = c.jet.*knob.value - at;
			at = std::abs(left) * knob.shown < flutes::ARRIVED * knob.most ? c.jet.*knob.value : at + share * left;
		}
		const auto &f = made;
		// The vibrato is in the breath, once the note is settled: the pressure swings, the jet follows as its square root.
		const double age = played / c.sampleRate;
		turn = std::fmod(turn + c.blow.vibratoRate * since / c.sampleRate, 1.0);
		since = 0;
		const double comes = std::clamp((age - c.blow.vibratoDelay) / flutes::VIBRATO_COMES, 0.0, 1.0);
		const double push = c.push * (c.blow.vibrato > 0.0 && comes > 0.0 ? std::sqrt(1.0 + c.blow.vibrato * comes * std::sin(2.0 * PI * turn)) : 1.0);
		edge = f.edge * (flutes::EDGE_SOFT + (flutes::EDGE_LOUD - flutes::EDGE_SOFT) * c.effort() * c.calmed);
		// The jet swings about edge x loop gain half-widths, more than a player's two (Fletcher, fig. 4): the offset
		// keeps its share of the swing.
		const double gain = edge * JET_LOOP_GAIN;
		offset = 0.5 * f.offset * gain / push; // a player who climbs to a harmonic aims at the edge (estimate)
		edge *= std::sqrt(push);
		swing = flutes::TURBULENCE_SWING;
		turbulence = f.noise * std::pow(flutes::BREATH_RANGE, 2.0 * (c.breath - flutes::NEUTRAL_BREATH));
		// Fletcher (JASA 117, 2005): the jet's deflection follows almost only the fundamental.
		const auto listen = [&](double travel) // periods of the note; what the poles add to it, in samples
		{
			const double spoken = 2.0 * PI * std::min(JET_DELAY_PERIODS_LOW * c.frequency / (travel * c.sampleRate), 0.25);
			listenKeep = std::exp(-spoken);
			const double re = 1.0 - listenKeep * std::cos(spoken), im = listenKeep * std::sin(spoken);
			listenGain = std::sqrt(re * re + im * im);
			return 2.0 * std::atan2(im, re) / (2.0 * PI * c.frequency) * travel / JET_DELAY_PERIODS_LOW * c.sampleRate;
		};
		const double lag = listen(periods);
		if (push != 1.0) // blown harder than the note asks, the jet comes sooner and speaks for what goes faster
			leadGoal = (periods - periods / push) * c.sampleRate / c.frequency - (lag - listen(periods / push));
		delaySamples = std::max(1, delaySamples - static_cast<int>(std::lround(lag)));
		leadGoal = std::min(leadGoal, delaySamples - 1.0);
		if (played > 0)
			late += delaySamples - was; // the fingers have moved, the jet goes on as it was: the lips take it to the new note
		// The jet carries its momentum into the pipe: the drive goes as the square of its speed (Fletcher & Rossing, chapter 16).
		loudGoal = push * push * c.opening;
		// The player gives the jet the speed that brings it to the edge in time for the note. A shorter delay is a
		// faster jet, and its turbulence rises with it.
		const double asked = f.length * c.frequency / (flutes::CONVECTION * periods), speed = asked * push;
		player.breathe(c.breathing, c.bars);
		// The chest is asked for the pressure of the note; whoever plays louder, harder or with wider lips has spent more air.
		player.blow(0.5 * AIR_DENSITY * asked * asked, speed * f.height * breath::LIP_WIDTH * c.opening * std::clamp(c.velocity, 0.0, 1.0));
		noiseKeep = std::exp(-2.0 * PI * std::min(flutes::TURBULENCE_STROUHAL * speed / f.height / c.sampleRate, 0.5));
		noiseGain = std::sqrt((1.0 + noiseKeep) / (1.0 - noiseKeep)) * (1.0 - noiseKeep);
	}

	double JetExciter::heardFrom(double before) const
	{
		const int whole = static_cast<int>(before);
		const auto at = [&](int ago) { return static_cast<double>(history[(writeIndex - ago + JET_MAX_DELAY_SAMPLES) % JET_MAX_DELAY_SAMPLES]); };
		const double part = before - whole;
		return part == 0.0 ? at(whole) : at(whole) + part * (at(whole + 1) - at(whole));
	}

	double JetExciter::next(const DrivePoint &point)
	{
		double heard = point.freeVelocity;
		for (auto &pole : listened)
			heard = pole = listenKeep * pole + listenGain * heard;
		history[writeIndex] = static_cast<float>(heard);
		++since;
		++played;
		lead += glide * (leadGoal - lead);
		loud += glide * (loudGoal - loud);
		const double arriving = heardFrom(delaySamples - lead - late);
		late *= catchUp;
		writeIndex = (writeIndex + 1) % JET_MAX_DELAY_SAMPLES;

		double gain = envelope.next();
		if (gain <= 0.0)
		{
			player.rest();
			return 0.0;
		}
		if (blownByMouth)
			gain *= player.blown();
		// The jet blows into the pipe when the delayed acoustic velocity points out of it (hence the sign):
		// with a half-period delay the drive is in phase with the velocity of the fundamental.
		// An edge off the jet's axis cuts it unevenly on its way in and out: the even harmonics.
		// The jet starts centred, where it answers best, and settles to its offset as the note builds up.
		const double swung = edge * arriving / (velocityScale * std::max(loud, flutes::FAINTEST));
		centring += (std::min(1.0, std::abs(swung)) - centring) * centringStep;
		const double deflection = -std::tanh(swung + centring * offset);
		coloured = noiseKeep * coloured + noiseGain * noise(rng);
		chiff *= chiffDecay;
		const double puff = kick;
		kick *= kickDecay;
		return loud * drive * puff + gain * loud * drive * (deflection + turbulence * (1.0 + chiff) * (1.0 + swing * deflection) * coloured);
	}
}
