// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"
#include "models/strings/JawariProfile.hpp"
#include "models/engine/ModeBuffer.hpp"

namespace instrument
{
	// Position-level Signorini contact. Each row is a barrier sample
	// projected on the retained modes and normalized for conditioning.
	class JawariContact
	{
	public:
		using Row = double[JIVA_MODE_CAPACITY];
		static void tune(const JawariProfile &profile, ModeBuffer &modes, double length, double mass, bool doublets);

		void reset() { points = 0; implicit = spring = 0.0; }
		double storedEnergy(int modes, const double *current, const double *previous) const;
		bool active() const { return points > 0; }
		void configure(const JawariProfile &profile, int modes, double length, bool doublets, Row *normal,
			double stepOverMass, double dt);
		// Returns the change in pickup displacement caused by contact. `carried`, if any, gathers how far the contact moved the
		// string along `bridge`, the shape each mode takes when the bridge moves: what the bridge is pushed back by.
		double project(int modes, const Row *normal, const double *previous, double *next, const double *pickup,
			const double *bridge = nullptr, double *carried = nullptr) const;

	private:
		static constexpr int N = bridge::CONTACTS;
		bool solve(int mask, const double *rhs, double *lambda) const;
		int points = 0;
		double clearance[N]{};
		double gram[N][N]{};
		Row cotton{};
		double spring = 0.0, implicit = 0.0, history = 0.0, overlap[N]{};
	};
}
