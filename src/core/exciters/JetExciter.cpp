// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/exciters/JetExciter.h"
#include <algorithm>
#include <cmath>
#include "core/player/BreathConstants.hpp"
#include <iterator>
#include "core/winds/FluteConstants.hpp"

namespace instrument
{
	JetExciter::JetExciter() : rng(EXCITER_NOISE_SEED) {}

	void JetExciter::noteOn(const ExcitationContext &c)
	{
		player.take(c.singer, breath::FULL, c.sampleRate);
		std::fill(std::begin(history), std::end(history), 0.0f);
		update(c);
		coloured = listened[0] = listened[1] = centring = 0.0;
		centringStep = 1.0 / (flutes::CENTRING_SECONDS * c.sampleRate);
		chiff = c.flute != nullptr ? c.flute->chiff : 0.0;
		chiffDecay = std::exp(-1.0 / (flutes::CHIFF_SECONDS * c.sampleRate));
		kick = c.flute != nullptr ? flutes::PUFF : 0.0;
		kickDecay = std::exp(-2.0 * c.frequency / c.sampleRate);
		envelope.start(c.flute != nullptr ? c.flute->attack : JET_ATTACK_SECONDS, JET_RELEASE_SECONDS, c.sampleRate);
	}

	void JetExciter::update(const ExcitationContext &c)
	{
		// Up to half hardness the jet speaks the fundamental; above it the player overblows towards the octave.
		const double overblow = std::clamp(2.0 * c.hardness - 1.0, 0.0, 1.0);
		const double periods = JET_DELAY_PERIODS_LOW + (JET_DELAY_PERIODS_HIGH - JET_DELAY_PERIODS_LOW) * overblow;
		delaySamples = std::clamp(static_cast<int>(periods * c.sampleRate / c.frequency), 1, JET_MAX_DELAY_SAMPLES - 1);
		velocityScale = std::max(c.targetVelocity(), 1e-12);
		drive = velocityScale * c.resistance() * JET_LOOP_GAIN;
		edge = noiseGain = 1.0;
		offset = swing = noiseKeep = listenKeep = 0.0;
		listenGain = 1.0;
		turbulence = JET_NOISE;
		blownByMouth = c.flute != nullptr; // an organ pipe has bellows
		if (!blownByMouth)
			return;
		const auto &f = *c.flute;
		edge = f.edge * (flutes::EDGE_SOFT + (flutes::EDGE_LOUD - flutes::EDGE_SOFT) * c.effort());
		// The jet swings about edge x loop gain half-widths, more than a player's two (Fletcher, fig. 4): the offset
		// keeps its share of the swing.
		const double gain = edge * JET_LOOP_GAIN;
		offset = 0.5 * f.offset * gain;
		swing = flutes::TURBULENCE_SWING;
		turbulence = f.breath * std::pow(flutes::BREATH_RANGE, 2.0 * (c.breath - flutes::NEUTRAL_BREATH));
		// Fletcher (JASA 117, 2005): the jet's deflection follows almost only the fundamental.
		const double spoken = 2.0 * PI * std::min(JET_DELAY_PERIODS_LOW * c.frequency / (periods * c.sampleRate), 0.25);
		listenKeep = std::exp(-spoken);
		const double re = 1.0 - listenKeep * std::cos(spoken), im = listenKeep * std::sin(spoken);
		listenGain = std::sqrt(re * re + im * im);
		const double lag = 2.0 * std::atan2(im, re) / (2.0 * PI * c.frequency) * periods / JET_DELAY_PERIODS_LOW;
		delaySamples = std::max(1, delaySamples - static_cast<int>(std::lround(lag * c.sampleRate)));
		// The player gives the jet the speed that brings it to the edge in time for the note. A shorter delay is a
		// faster jet, and its turbulence rises with it.
		const double speed = f.jetLength * c.frequency / (flutes::CONVECTION * periods);
		player.breathe(c.breathing, c.bars);
		player.blow(0.5 * AIR_DENSITY * speed * speed, speed * f.jetHeight * breath::LIP_WIDTH);
		noiseKeep = std::exp(-2.0 * PI * std::min(flutes::TURBULENCE_STROUHAL * speed / f.jetHeight / c.sampleRate, 0.5));
		noiseGain = std::sqrt((1.0 + noiseKeep) / (1.0 - noiseKeep)) * (1.0 - noiseKeep);
	}

	double JetExciter::next(const DrivePoint &point)
	{
		double heard = point.freeVelocity;
		for (auto &pole : listened)
			heard = pole = listenKeep * pole + listenGain * heard;
		history[writeIndex] = static_cast<float>(heard);
		int readIndex = writeIndex - delaySamples;
		if (readIndex < 0)
			readIndex += JET_MAX_DELAY_SAMPLES;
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
		const double swung = edge * history[readIndex] / velocityScale;
		centring += (std::min(1.0, std::abs(swung)) - centring) * centringStep;
		const double deflection = -std::tanh(swung + centring * offset);
		coloured = noiseKeep * coloured + noiseGain * noise(rng);
		chiff *= chiffDecay;
		const double puff = kick;
		kick *= kickDecay;
		return drive * puff + gain * drive * (deflection + turbulence * (1.0 + chiff) * (1.0 + swing * deflection) * coloured);
	}
}
