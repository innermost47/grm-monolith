// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/bodies/BesselTest.h"
#include <cmath>
#include <cstdio>
#include "core/bodies/Bessel.h"

namespace grmtest
{
	namespace
	{
		constexpr double TOLERANCE = 1e-12;

		struct Reference
		{
			int order;
			double x;
			double value;
		};

		// Abramowitz & Stegun, Handbook of Mathematical Functions, tables 9.1 and 9.2 (and their zeros, table 9.5).
		constexpr Reference REFERENCES[] = {
			{0, 1.0, 0.7651976865579666}, {1, 1.0, 0.4400505857449335}, {0, 5.0, -0.1775967713143383},
			{1, 10.0, 0.04347274616886144}, {5, 10.0, -0.2340615281867936}, {10, 10.0, 0.2074861066333589},
			{0, 2.404825557695773, 0.0}, {3, 6.380161895923984, 0.0}, {9, 13.35430047743842, 0.0}};
	}

	bool BesselTest::run()
	{
		double worst = 0.0;
		for (const auto &r : REFERENCES)
			worst = std::fmax(worst, std::abs(instrument::Bessel::firstKind(r.order, r.x) - r.value));
		const bool ok = worst < TOLERANCE;
		std::printf("    [%s] J_n(x) against the tables: worst error %.1e (need < %.0e)\n", ok ? "ok" : "FAIL", worst, TOLERANCE);
		return ok;
	}
}
