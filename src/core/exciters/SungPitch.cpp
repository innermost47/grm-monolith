// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/exciters/SungPitch.h"
#include <algorithm>
#include <cmath>
#include "core/engine/CoreConstants.hpp"
#include "core/winds/VocalConstants.hpp"

namespace instrument
{
	namespace
	{
		constexpr double ARRIVED = 1e-3; // octaves: a cent or so
		// A drawn line. Trained and untrained voices change note at most so fast, in semitones a second over the semitones they go (Xu & Sun, JASA 111,
		// 2002); what has a weight and is held back sets out and lands softly, and goes at its fastest 1/e of the way over its time constant.
		constexpr double UP = 10.8, UP_MORE = 5.6, DOWN = 8.9, DOWN_MORE = 6.2;
		constexpr double DRAWN_OUT = 5.0;	// how much slower the longest slide is (estimate)
		constexpr double LANDED = 4.74;		// time constants, to within a twentieth
		constexpr double SHARE = 0.35, LINGERS = 1.15; // of the note before, and what the longest slide adds: in a run the voice slides less (estimates)
		constexpr double ANOTHER = 0.03;	// octaves at once: another note, not a bend
		constexpr double FOLLOWS = 0.02;	// s, behind a bend (estimate)
		constexpr double REACHES = 0.05;	// s, up to the first note (estimate)
		constexpr double NEAR = 2e-3, SLOW = 0.02; // octaves, octaves a second: there
		constexpr double BLOOMS = 0.5, BLOOM = 1.2; // s, before a fine vibrato comes, and for it to open (estimates)
	}

	void SungPitch::turnTo(double wanted)
	{
		const double way = wanted - current, semitones = SEMITONES_PER_OCTAVE * std::abs(way);
		const double fastest = semitones / (std::exp(1.0) * (way > 0.0 ? UP + UP_MORE * semitones : DOWN + DOWN_MORE * semitones));
		slowness = std::max({FOLLOWS, fastest, std::min(fastest * (1.0 + DRAWN_OUT * line.slide), (SHARE + LINGERS * line.slide) * held() / LANDED)});
		began = seconds;
	}

	void SungPitch::start(int singer, double hz, double depth, double sampleRate, double drifts)
	{
		step = vocal::PITCH_REFRESH_SAMPLES / sampleRate;
		slideKeep = std::exp(-step / vocal::SLIDE_SECONDS);
		// The section takes neither its vibrato nor its drift from one another.
		vibratoRate = VIBRATO_RATE_HZ * (1.0 + vocal::VIBRATO_RATE_SPREAD * singer);
		vibratoCents = depth;
		drifting = drifts;
		offset = vocal::DRIFT_SINGER_OFFSET * singer;
		seconds = breath = began = swung = 0.0;
		target = std::log2(hz);
		current = target - (line.drawn ? line.scoop : vocal::SCOOP_CENTS) / CENTS_PER_OCTAVE;
		speed = 0.0;
		slowness = REACHES;
		countdown = 0;
	}

	void SungPitch::join(double hz, double depth)
	{
		vibratoCents = depth;
		aim(hz);
		if (began != seconds)
			turnTo(target);
	}

	void SungPitch::aim(double hz)
	{
		const double wanted = std::log2(hz);
		if (line.drawn && std::abs(wanted - target) > ANOTHER)
			turnTo(wanted);
		target = wanted;
	}

	void SungPitch::refresh()
	{
		seconds += step;
		if (line.drawn)
		{
			const double away = current - target, go = (speed + away / slowness) * step, keep = std::exp(-step / slowness);
			current = target + (away + go) * keep;
			speed = (speed - go / slowness) * keep;
			if (std::abs(current - target) < NEAR && std::abs(speed) < SLOW)
				slowness = FOLLOWS;
		}
		else
			current = target + (current - target) * slideKeep;
		double drift = 0.0;
		for (double rate : vocal::DRIFT_RATES_HZ)
			drift += std::sin(2.0 * PI * rate * (seconds + offset));
		// A new target changes the slide time. Only a new breath starts the vibrato of a sung line again.
		const double elapsed = line.drawn ? sung() : held();
		const double grown = std::clamp((elapsed - (line.drawn ? BLOOMS : vocal::VIBRATO_DELAY_SECONDS)) / (line.drawn ? BLOOM : vocal::VIBRATO_GROWTH_SECONDS), 0.0, 1.0);
		const double settled = line.drawn ? grown * grown * (3.0 - 2.0 * grown) : grown;
		const double wanted = settled * vibratoCents;
		swung = wanted > swung ? wanted : wanted + (swung - wanted) * slideKeep; // it goes out with the slide
		const double cents = swung * std::sin(2.0 * PI * vibratoRate * (seconds + offset));
		hertz = std::exp2(current + cents / CENTS_PER_OCTAVE) * (1.0 + vocal::DRIFT_DEPTH * drifting * drift);
	}

	double SungPitch::muscles() const { return std::exp2(std::abs(current - target) < ARRIVED ? target : current); }

	double SungPitch::next()
	{
		if (--countdown < 0)
		{
			refresh();
			countdown = vocal::PITCH_REFRESH_SAMPLES - 1;
		}
		return hertz;
	}
}
