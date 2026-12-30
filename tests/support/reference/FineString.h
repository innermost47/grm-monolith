// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "models/bodies/BodyModuleParams.hpp"
#include "models/strings/JawariProfile.hpp"

namespace grmtest
{
	// A string on its jawari, followed far more finely than a voice can afford: hundreds of modes and tiny steps, with the
	// contact written on speeds (Moreau and Jean's scheme, as Issanchou et al., JASA 143, 2018) where the engine writes it on
	// positions. What the engine has to match.
	class FineString
	{
	public:
		FineString(const instrument::BodyModuleParams &string, double hz, const instrument::JawariProfile &curve, double sampleRate);
		void tick(double force); // over one sample
		double energy(int modes) const; // J, of the lowest ones

	private:
		static constexpr int POINTS = instrument::bridge::CONTACTS;
		void step(double force);
		double at(int point, const std::vector<double> &shape) const; // m above the curve
		double mass = 0.0, h = 0.0;
		std::vector<double> omega, a1, a2, driven, now, before, next;
		std::vector<double> rows[POINTS];
		double gap[POINTS]{}, gram[POINTS][POINTS]{};
	};
}
