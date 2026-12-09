// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// Prime numbers for delay lengths: distinct primes are mutually prime, so the echoes of the delays they set
	// never coincide.
	class Primes
	{
	public:
		static bool isPrime(int n);
		// The smallest prime at or above n.
		static int next(int n);
	};
}
