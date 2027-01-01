// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/winds/AirwayModes.hpp"
#include "models/winds/AirwayShape.hpp"

namespace instrument
{
	// The resonances of an airway from its shape alone: its air as masses and springs, between walls that yield, with the
	// losses of the walls (viscosity, heat, motion) and of the sound that leaves by the lips.
	class AirwayAcoustics
	{
	public:
		static AirwayModes solve(const AirwayShape &shape, int modes = AIRWAY_MODES);
		// The same for a shape that has just moved: `modes` come in as they were and are followed, some thirty times faster.
		// One that jumped too far to be followed is searched for afresh.
		static void follow(const AirwayShape &shape, AirwayModes &modes);
		// The resonance of that order alone (Hz), looked for near `guess`.
		static double resonance(const AirwayShape &shape, int order, double guess);

	private:
		explicit AirwayAcoustics(const AirwayShape &shape);
		// How many resonances lie under this squared pulsation (Sturm), leaving the pivots of the elimination in `pivot`.
		int below(double square);
		// The pressure along the airway when it rings there, for a unit of energy, and the squared pulsation it tells
		// (Rayleigh's quotient): three times as many exact digits.
		double shapeAt(double square, double (&pressure)[AIRWAY_SECTIONS]);
		double search(int order, double (&pressure)[AIRWAY_SECTIONS]); // by halving, then by the quotient
		bool settle(double &square, double (&pressure)[AIRWAY_SECTIONS]); // by the quotient alone, on the nearest one
		void record(AirwayModes &modes, int order, double square, const double (&pressure)[AIRWAY_SECTIONS]) const;
		double decay(double pulsation, const double (&pressure)[AIRWAY_SECTIONS]) const;

		double step, velum, area[AIRWAY_SECTIONS], wall[AIRWAY_SECTIONS]; // m, sections, m^2, m^2
		double compliance[AIRWAY_SECTIONS], stiffness[AIRWAY_SECTIONS], inertance[AIRWAY_SECTIONS];
		double mobility[AIRWAY_SECTIONS], link[AIRWAY_SECTIONS]; // one over the inertance, and its square
		double friction[AIRWAY_SECTIONS], heating[AIRWAY_SECTIONS]; // losses of the walls, over the root of the pulsation
		double pivot[AIRWAY_SECTIONS] = {};
		// What hangs on one section: the pockets beside the larynx, from their opening down. The first link is their way into the airway.
		struct Branch
		{
			static constexpr int PARTS = AirwayPockets::PARTS;
			int at = -1;
			double compliance[PARTS] = {}, stiffness[PARTS] = {}, mobility[PARTS] = {}, friction[PARTS] = {}, heating[PARTS] = {}, wall[PARTS] = {};
			double pivot[PARTS] = {}, pressure[PARTS] = {};
		} side;
		double missed = 0.0; // how far, at most, the last pulsation tried was from a resonance (squared pulsation)
	};
}
