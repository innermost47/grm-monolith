// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include "models/gestures/LfoTarget.hpp"

namespace instrument
{
	// Where the organs of a mouth stand, each over its whole travel, 0..1. The vowel is whatever comes out of it. At rest,
	// the mouth of "father".
	struct MouthGesture
	{
		double jaw = 0.367;	   // shut, wide open
		double tongue = 0.212; // back, front
		double height = 0.346; // lying flat, heaped up against the palate
		double lips = 0.799;   // pursed, spread
		double larynx = 0.584; // sunk, raised
		double velum = 0.0;	   // the soft palate: shut, open on the nose
		double ring = 0.0;	   // the tube just above the folds: at rest, drawn in as far as a singer who carries over an orchestra
		double push = 0.0;	   // the lips, forward: 0 for a mouth whose larynx counts it, 1 as far as they go

		// The place an LFO or a curve moves, none for another target.
		double *organ(int target)
		{
			switch (target)
			{
			case LfoJaw: return &jaw;
			case LfoTongue: return &tongue;
			case LfoTongueHeight: return &height;
			case LfoLips: return &lips;
			case LfoLarynx: return &larynx;
			case LfoVelum: return &velum;
			default: return nullptr;
			}
		}

		bool operator==(const MouthGesture &o) const
		{
			return jaw == o.jaw && tongue == o.tongue && height == o.height && lips == o.lips && larynx == o.larynx && velum == o.velum && ring == o.ring && push == o.push;
		}
		bool operator!=(const MouthGesture &o) const { return !(*this == o); }

		// The way from one place to another, every organ moving together.
		MouthGesture towards(const MouthGesture &o, double share) const
		{
			const auto go = [share](double from, double to) { return from + share * (to - from); };
			return {go(jaw, o.jaw), go(tongue, o.tongue), go(height, o.height), go(lips, o.lips), go(larynx, o.larynx), go(velum, o.velum), go(ring, o.ring), go(push, o.push)};
		}
	};
}
