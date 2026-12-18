// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/CoreConstants.hpp"
#include "models/JawariProfile.hpp"

namespace instrument
{
	// Position-level Signorini contact. Each row is a barrier sample
	// projected on the retained modes and normalized for conditioning.
	class JawariContact
	{
	public:
		using Row = double[MODES_PER_MODULE];

		void reset() { points = 0; }
		bool active() const { return points > 0; }
		void configure(const JawariProfile &profile, int modes, double length, bool doublets, Row *normal);
		// Returns the change in pickup displacement caused by contact.
		double project(int modes, const Row *normal, const double *previous, double *next, const double *pickup) const;

	private:
		static constexpr int N = bridge::CONTACTS;
		bool solve(int mask, const double *rhs, double *lambda) const;
		int points = 0;
		double clearance[N]{};
		double gram[N][N]{};
	};
}
