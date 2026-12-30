// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/room/Primes.h"

namespace instrument
{
	bool Primes::isPrime(int n)
	{
		if (n < 2)
			return false;
		for (int d = 2; d * d <= n; ++d)
		{
			if (n % d == 0)
				return false;
		}
		return true;
	}

	int Primes::next(int n)
	{
		while (!isPrime(n))
			++n;
		return n;
	}
}
