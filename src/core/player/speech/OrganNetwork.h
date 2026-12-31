// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// Where organs go over the coming milliseconds, as one network: a node is where one of them stands at one millisecond. Three kinds of relations
	// hold them, and the movement is their balance: a sound claims some organs, more or less firmly, and leaves the others alone; flesh has a weight
	// and would rather not change its course; organs answer for one another. Nothing says how to go from one sound to the next: that is the answer.
	// What is already done holds the beginning, so that a mouth can be asked again at any time without a jump: when all was known beforehand, the way is the same.
	// It is large and holds nothing between two answers: whoever is played by one thread shares it.
	class OrganNetwork
	{
	public:
		static constexpr int MOST_ORGANS = 5, MOST = 300; // ms
		struct Past { double last = 0.0, before = 0.0; }; // the two milliseconds before
		// `inertia`: ms for each organ, how slowly it changes course against a claim of strength one. `past`: one for each, none when nothing came before.
		void begin(int length, int organs, const double *inertia, const Past *past);
		// From `from` to `to` (ms from the beginning) that organ is wanted there.
		void claim(int from, int to, int organ, double place, double strength);
		// Meanwhile `one` plus `share` of `other` is wanted at `sum`.
		void relate(int from, int to, int one, int other, double share, double sum, double strength);
		void settle();
		double at(int ms, int organ) const { return right[ms * k + organ]; }

	private:
		static constexpr int BAND = 2 * MOST_ORGANS + 1;
		double *row(int node) { return left + node * band; } // what ties it to itself, then to those after it
		int n = 0, k = 1, band = 3;
		double left[MOST * MOST_ORGANS * BAND], right[MOST * MOST_ORGANS];
	};
}
