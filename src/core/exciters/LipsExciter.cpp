// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/exciters/LipsExciter.h"
#include <algorithm>
#include <cmath>
#include "core/player/BreathConstants.hpp"
#include "core/player/LipAnatomy.hpp"
#include "core/player/voice/SingerAirways.h"
#include "models/winds/MouthGesture.hpp"

namespace instrument
{
	namespace
	{
		// A deep drone takes the air of breath::LIP_FLOW; smaller lips let less through. A toot is played as on a trumpet:
		// blown much harder through lips held tight, which let less air pass (estimates).
		constexpr double TOOT_PRESSURE = 3.03, TOOT_FLOW = 0.538;
		// Lips held firm let half as much air through as soft ones, for the same breath (estimate).
		constexpr double FIRMNESS = 1.0;
		// Lips that overblow, against the note: how tight they are held (pressed, they sing sharper), and the drone whose lips
		// are as large. In any mouth, these reach the second resonance rather than the first (estimates).
		constexpr double TOOT_HOLD = 0.166, TOOT_LIPS = 0.317;
		constexpr double FLAPPING = 42.0; // Hz, how low a hand slackens them (measured: under it, a drone grows by 8 dB and jumps)
		constexpr double PURSED = 0.7; // size of the part that buzzes once the lips are pursed, against lips at rest (estimate)
		constexpr double ATTACK_SECONDS = 0.03, TONGUE_STOP = 0.05; // (estimates)
		constexpr double BORE_PEAK = 2.1e7;	  // Pa.s/m^3, the first resonance of a didgeridoo: what lips expect of any body
		constexpr double PLAIN_FORCE = 3.0;	  // of the force knob
		constexpr double BODY_LEVEL = 6.0;	  // how a body that is no bore moves under a loud breath, against a sustained stroke

		double between(const double (&ends)[2], double effort) { return ends[0] * std::pow(ends[1] / ends[0], effort); }
	}

	LipsExciter::LipsExciter()
	{
		SingerAirways::get(); // solved here, never on the audio thread
	}

	void LipsExciter::noteOn(const ExcitationContext &c)
	{
		player.take(c.singer, breath::FULL, c.sampleRate);
		toot = c.lips.toot;
		held = 0;
		update(c);
		attack(c.sampleRate);
	}

	void LipsExciter::attack(double sampleRate) { envelope.start(ATTACK_SECONDS, REED_RELEASE_SECONDS, sampleRate); }

	void LipsExciter::update(const ExcitationContext &c)
	{
		if (toot != c.lips.toot && envelope.isActive() && !envelope.isReleasing())
		{
			// The tongue cuts the breath while the bore forgets the note it was on, and the lips start again on the other.
			held = static_cast<int>(TONGUE_STOP * c.sampleRate);
			toot = c.lips.toot;
			player.tongue();
			attack(c.sampleRate);
		}
		// Slackened by the hand, they swell and let more air through, which is what drags the note down. Too low, they only flap.
		const double drone = c.lipFrequency * c.lipPull, note = std::max(drone * c.lipTension, std::min(drone, FLAPPING));
		const double effort = c.lipEffort < 0.0 ? c.effort() : c.lipEffort;
		const double size = Embouchure::sizeAt(toot ? TOOT_LIPS * note : note) * (PURSED + (1.0 - PURSED) * c.lipSpread / MouthGesture{}.lips);
		player.breathe(c.breathing, c.bars);
		player.press(c.mouth);
		player.buzz(toot ? TOOT_HOLD * note : note, size, note, c.lipBreath * between(breath::LIP_PRESSURE, effort) * (toot ? TOOT_PRESSURE : 1.0),
			between(breath::LIP_FLOW, effort) * (toot ? TOOT_FLOW : 1.0) * size * size * std::exp2(FIRMNESS * (0.5 - c.hardness)));
		player.pinch(c.lips.shut);
		player.call(c.lipFrequency * c.lipPull * std::exp2(c.lips.interval / SEMITONES_PER_OCTAVE), c.lips.call);
		sniff = c.lips.nose;
		if (c.bore > 0.0)
			perVelocity = perFlow = AIR_DENSITY * SPEED_OF_SOUND; // the bank counts the air of a tube by its velocity
		else
		{
			perVelocity = breath::LIP_PRESSURE[1] / std::max(BODY_LEVEL * c.velocityOf(PLAIN_FORCE, 1.0), 1e-12);
			perFlow = BORE_PEAK * c.resistance() / perVelocity;
		}
	}

	double LipsExciter::next(const DrivePoint &point)
	{
		const double gain = held > 0 ? 0.0 : envelope.next();
		if (gain <= 0.0 && held == 0)
		{
			player.rest();
			return 0.0;
		}
		held -= held > 0;
		return perFlow * player.buzzed(gain, sniff, perVelocity * point.freeVelocity, perVelocity * perFlow * std::max(0.0, point.admittance));
	}
}
