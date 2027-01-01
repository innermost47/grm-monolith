// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/voice/FoldMuscles.h"
#include <algorithm>
#include <cmath>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	namespace
	{
		constexpr double DENSITY = 1040.0;								 // kg/m^3
		constexpr double ACTIVE_STRESS = 1.05e5;						 // Pa, of the muscle fully contracted
		constexpr double ADDUCTION = 0.5;								 // of the muscles that bring the folds together
		constexpr double SLACKEST = 0.12; // least cricothyroid effort that still sings, estimate
		constexpr double BODY_OVER_COVER = 20.0, LINK = 5.0;				 // of cushions, and of the ventricular folds, that move as one: estimates
		constexpr double CUSHION_STRING = 0.3; // of a cushion's spring: fat and glands, hardly a string (estimate)
		constexpr double CUSHION_DAMPING = 0.2, CUSHION_TOP_DAMPING = 1.2; // softer and wetter than the vocal folds, estimates
		constexpr int HALVINGS = 24;

		// Passive stress of a layer (Pa) against strain: straight, then exponential.
		struct Fibre { double rise, bend, linear, stiff, power; };
		constexpr Fibre MUCOSA{-0.5, -0.35, 500.0, 30000.0, 4.4}, LIGAMENT{-0.5, 0.0, 400.0, 1393.0, 17.0}, MUSCLE{-0.5, -0.05, 1000.0, 1500.0, 6.5};

		double stress(const Fibre &f, double strain)
		{
			const double line = strain < f.rise ? 0.0 : -f.linear / f.rise * (strain - f.rise);
			const double past = strain - f.bend;
			return line + (past > 0.0 ? f.stiff * (std::exp(f.power * past) - 1.0 - f.power * past) : 0.0);
		}
	}

	FoldMechanics FoldMuscles::hold(const FoldAnatomy &a, double ta, double ct, const FoldTissue &tissue)
	{
		FoldMechanics f;
		f.lowerDamping = tissue.lowerDamping;
		f.upperDamping = tissue.upperDamping;
		f.bodyDamping = tissue.bodyDamping;
		f.contact = tissue.contact;
		const double mucosa = tissue.mucosa * a.mucosa, ligaments = tissue.ligament * a.ligament;
		const double strain = 0.2 * (3.0 * ct - ta) - 0.2 * ADDUCTION;
		f.length = a.length * (1.0 + strain);
		f.height = a.height / (1.0 + 0.8 * strain);
		f.lowerHeight = (1.0 + ta) * f.height / 3.0;
		const double body = (ta * a.muscle + 0.5 * ligaments) / (1.0 + 0.2 * strain);
		const double cover = (mucosa + 0.5 * ligaments) / (1.0 + 0.2 * strain);
		const double active = std::max(0.0, 1.0 - 1.07 * (strain - 0.4) * (strain - 0.4)) * ACTIVE_STRESS * ta;
		const double ligament = 0.5 * stress(LIGAMENT, strain) * ligaments;
		const double coverStress = (ligament + stress(MUCOSA, strain) * mucosa) / cover;
		const double bodyStress = (ligament + (active + stress(MUSCLE, strain)) * a.muscle) / body;
		const double share = f.lowerHeight / f.height, upper = f.height - f.lowerHeight, face = f.length * f.height;
		const double pull = PI * PI * coverStress / f.length * cover;
		f.lowerMass = DENSITY * f.length * f.lowerHeight * cover;
		f.upperMass = DENSITY * f.length * upper * cover;
		f.bodyMass = DENSITY * face * body;
		f.lowerSpring = 2.0 * tissue.coverShear * face / cover * share + pull * f.lowerHeight;
		f.upperSpring = 2.0 * tissue.coverShear * face / cover * (1.0 - share) + pull * upper;
		f.bodyString = PI * PI * bodyStress / f.length * body * f.height;
		f.lowerString = pull * f.lowerHeight;
		f.upperString = pull * upper;
		f.bodySpring = 2.0 * tissue.bodyShear * face / body + f.bodyString;
		const double split = share * (1.0 - share);
		f.link = (0.5 * tissue.coverShear * f.length * cover / f.height / (1.0 / 3.0 - split) - 2.0 * tissue.coverShear * face / cover) * split;
		return f;
	}

	FoldMechanics FoldMuscles::reach(const FoldAnatomy &a, double hz, const FoldTissue &tissue)
	{
		const auto at = [&](double ct) { return hold(a, tissue.relaxed + (tissue.stretched - tissue.relaxed) * ct, ct, tissue); };
		double low = SLACKEST, high = 1.0;
		for (int i = 0; i < HALVINGS; ++i)
		{
			const double middle = 0.5 * (low + high);
			(at(middle).frequency() < hz ? low : high) = middle;
		}
		auto folds = at(0.5 * (low + high));
		// Beyond the reach of the muscles, lower asks for larger folds, higher for thinner ones.
		const double beyond = hz / folds.frequency();
		for (double *mass : {&folds.lowerMass, &folds.upperMass, &folds.bodyMass})
			*mass /= beyond;
		for (double *spring : {&folds.lowerSpring, &folds.upperSpring, &folds.bodySpring, &folds.link, &folds.lowerString, &folds.upperString, &folds.bodyString})
			*spring *= beyond;
		return folds;
	}

	FoldMechanics FoldMuscles::cushion(const FoldAnatomy &a, double hz, double link, double lower)
	{
		FoldMechanics f;
		f.length = a.length;
		f.height = a.height;
		f.lowerHeight = lower * a.height;
		const double face = DENSITY * f.length * f.height;
		f.lowerMass = lower * face * a.mucosa;
		f.upperMass = (1.0 - lower) * face * a.mucosa;
		f.bodyMass = face * (a.ligament + a.muscle);
		const auto spring = [hz](double mass) { return mass * 4.0 * PI * PI * hz * hz; };
		f.lowerSpring = spring(f.lowerMass);
		f.upperSpring = spring(f.upperMass);
		f.link = link * 0.5 * (f.lowerSpring + f.upperSpring);
		f.bodySpring = BODY_OVER_COVER * spring(f.bodyMass);
		f.lowerString = CUSHION_STRING * f.lowerSpring;
		f.upperString = CUSHION_STRING * f.upperSpring;
		f.bodyString = CUSHION_STRING * f.bodySpring;
		return f;
	}

	FoldMechanics FoldMuscles::ventricular(const FoldAnatomy &a, double hz)
	{
		auto f = cushion(a, hz, LINK);
		f.lowerDamping = CUSHION_DAMPING;
		f.upperDamping = CUSHION_TOP_DAMPING;
		return f;
	}

	double FoldMechanics::frequency() const
	{
		const double spring = lowerSpring + upperSpring, mass = lowerMass + upperMass;
		const double a = spring / mass, b = (spring + bodySpring) / bodyMass, c = spring * spring / (mass * bodyMass);
		return std::sqrt(0.5 * (a + b) - std::sqrt(0.25 * (a - b) * (a - b) + c)) / (2.0 * PI);
	}
}
