// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/winds/Physique.hpp"
#include "models/winds/Singer.hpp"

// The people who play. Where no figure was found, the comment says "estimate".
namespace instrument::physique
{
	constexpr double WATER = 98.0665; // Pa per cmH2O

	// The vital capacity of European adults, height in metres and age in years: Quanjer et al., "Lung volumes and forced
	// ventilatory flows", European Respiratory Journal 6, supplement 16, 1993.
	constexpr double manCapacity(double height, double years) { return 1e-3 * (6.10 * height - 0.028 * years - 4.65); }
	constexpr double womanCapacity(double height, double years) { return 1e-3 * (4.66 * height - 0.026 * years - 3.28); }

	constexpr Physique PEOPLE[SINGER_COUNT] = {
		// Hardest breaths: Lausted et al., "Maximum static inspiratory and expiratory pressures with different lung
		// volumes", BioMedical Engineering OnLine 5:29, 2006 (figures of its abstract; breaths in, tables 2 and 3).
		// Mouths: the water they hold, means of 100 adults ("A preliminary study of the maximum volume of oral cavity",
		// Journal of Practical Stomatology, 2017).
		// Vocal folds: Titze & Story, "Rules for controlling low-dimensional vocal fold models with muscle activation",
		// JASA 112, 2002. Ventricular folds, 5 mm above: length and height after Bailly et al., "Ventricular-fold dynamics
		// in human phonation", JSLHR 57, 2014; the depth that moves is an estimate.
		{manCapacity(1.76, 30.0), {63.0 * WATER, 97.0 * WATER}, 102.0 * WATER, 1.18e-4, 1.0, 120.0,
		 {0.016, 0.003, 0.002, 0.002, 0.004}, {0.016, 0.005, 0.003, 0.0015, 0.003}},
		{womanCapacity(1.64, 30.0), {39.0 * WATER, 61.0 * WATER}, 66.0 * WATER, 9.2e-5, 1.0 / 1.15, 190.0, // windpipe: estimate
		 {0.010, 0.002, 0.0015, 0.0015, 0.003}, {0.011, 0.0035, 0.0022, 0.0012, 0.0022}},
		// A child of about ten: estimates, the folds between the woman's and a newborn's.
		{0.0022, {39.0 * WATER, 61.0 * WATER}, 66.0 * WATER, 6e-5, 1.0 / 1.45, 280.0,
		 {0.008, 0.0018, 0.0013, 0.0013, 0.0026}, {0.009, 0.003, 0.0018, 0.001, 0.0018}}};

	// What a person's glottis measures against a man's.
	constexpr double smaller(int who) { return PEOPLE[who].folds.length / PEOPLE[SingerMan].folds.length; }
}
