// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/AirwayShape.hpp"
#include "models/FoldAnatomy.hpp"
#include "models/Singer.hpp"

// The organ of a singer, measured on people. Where no figure was found, the comment says "estimate".
namespace instrument::anatomy
{
	// Air at body temperature, saturated.
	constexpr double AIR_DENSITY = 1.14;	  // kg/m^3
	constexpr double SOUND_SPEED = 350.0;	  // m/s
	constexpr double AIR_VISCOSITY = 1.86e-5; // Pa.s
	constexpr double THERMAL_DIFFUSION = 2.3e-5; // m^2/s, conductivity over density times heat capacity
	constexpr double HEAT_RATIO_EXCESS = 0.4;	 // gamma - 1
	// Walls of the airway: Ishizaka, French & Flanagan, "Direct determination of vocal tract wall impedance", IEEE Trans. ASSP 23, 1975.
	constexpr double WALL_MASS = 15.0;			// kg/m^2
	constexpr double WALL_RESISTANCE = 1.6e4; // Pa.s/m

	// A man's airway from the glottis to the lips on five vowels, by magnetic resonance: Story, "Comparison of magnetic
	// resonance imaging-based vocal tract area functions obtained from the same speaker in 1994 and 2002", JASA 123, 2008, table I.
	enum Vowel { VowelA, VowelE, VowelI, VowelO, VowelU, VOWELS };
	constexpr AirwayShape MAN[VOWELS] = {
		{0.00388, // father
		 {0.56, 0.62, 0.66, 0.78, 0.97, 1.16, 1.12, 0.82, 0.55, 0.45, 0.37, 0.29, 0.21, 0.15, 0.16,
		  0.25, 0.34, 0.43, 0.54, 0.61, 0.67, 0.98, 1.76, 2.75, 3.52, 4.08, 4.74, 5.61, 6.60, 7.61,
		  8.48, 9.06, 9.29, 9.26, 9.06, 8.64, 7.91, 6.98, 6.02, 5.13, 4.55, 4.52, 4.71, 4.72}},
		{0.00393, // bet
		 {0.37, 0.30, 0.24, 0.23, 0.29, 0.41, 0.58, 0.82, 0.97, 0.82, 0.62, 0.54, 0.54, 0.68, 1.09,
		  1.62, 2.03, 2.35, 2.51, 2.39, 2.22, 2.13, 2.00, 1.78, 1.58, 1.43, 1.31, 1.23, 1.24, 1.38,
		  1.61, 1.82, 1.96, 2.01, 2.00, 1.95, 1.77, 1.48, 1.30, 1.21, 1.10, 0.99, 0.91, 0.78}},
		{0.00384, // beet
		 {0.51, 0.59, 0.62, 0.72, 1.24, 2.30, 3.30, 3.59, 3.22, 2.86, 3.00, 3.61, 4.39, 4.95, 5.17,
		  5.16, 5.18, 5.26, 5.20, 5.02, 4.71, 4.13, 3.43, 2.83, 2.32, 1.83, 1.46, 1.23, 1.08, 0.94,
		  0.80, 0.67, 0.55, 0.46, 0.40, 0.36, 0.35, 0.35, 0.38, 0.51, 0.74, 0.92, 0.96, 0.91}},
		{0.00395, // bought
		 {0.27, 0.43, 0.54, 0.67, 0.83, 0.92, 0.89, 0.73, 0.55, 0.44, 0.37, 0.28, 0.18, 0.14, 0.15,
		  0.14, 0.13, 0.14, 0.18, 0.20, 0.23, 0.49, 1.03, 1.58, 2.06, 2.61, 3.35, 4.34, 5.51, 6.70,
		  7.75, 8.63, 9.29, 9.59, 9.42, 8.78, 7.82, 6.50, 4.95, 3.47, 2.15, 1.38, 1.11, 0.90}},
		{0.00445, // boot
		 {0.54, 0.61, 0.66, 0.75, 1.13, 1.99, 2.83, 2.90, 2.52, 2.40, 2.83, 3.56, 3.99, 3.89, 3.50,
		  3.04, 2.64, 2.44, 2.31, 2.07, 1.80, 1.52, 1.14, 0.74, 0.42, 0.22, 0.14, 0.20, 0.47, 0.89,
		  1.15, 1.42, 2.17, 3.04, 3.69, 4.70, 5.74, 5.41, 3.82, 2.34, 1.35, 0.65, 0.29, 0.16}}};
	// A woman's against a man's, by region: Story, Hoffman & Titze, "Volumetric image-based comparison of male and
	// female vocal tract shapes", SPIE 3033, 1997, table 2. The mean area ratio is an estimate.
	constexpr double EPILARYNX = 0.024, MOUTH = 0.084; // m, of the man's: above the glottis, behind the lips
	constexpr double WOMAN_EPILARYNX = 0.77, WOMAN_PHARYNX = 0.63, WOMAN_MOUTH = 1.05, WOMAN_AREA = 0.88;
	// A child of about ten against a woman: an estimate, from their third formants in Peterson & Barney (1952).
	constexpr double CHILD_LENGTH = 0.86, CHILD_AREA = 0.72;

	// The jaw dropped on a high note, against the vowel a: the mouth flares up to this area at the lips and the larynx
	// rises. Estimates, for the first resonance to reach about 1100 Hz in a soprano (Joliveau, Smith & Wolfe 2004).
	constexpr double WIDEST_LIPS = 3.5, RAISED_LARYNX = 0.88;

	// Under the glottis, the trachea and the bronchi down to the twelfth division, closed by the lungs which absorb:
	// Weibel, Morphometry of the Human Lung, 1963. Length (m) and total section (cm^2) of each generation.
	struct Bronchi { double length, area; };
	constexpr Bronchi AIRWAYS[] = {{0.12, 2.54}, {0.0476, 2.33}, {0.019, 2.13}, {0.0076, 2.0}, {0.0127, 2.48}, {0.0107, 3.11}, {0.009, 3.96},
		{0.0076, 5.1}, {0.0064, 6.95}, {0.0054, 9.56}, {0.0046, 13.4}, {0.0039, 19.6}, {0.0033, 28.8}};
	constexpr int LUNG_MODES = 6;
	constexpr double LUNG_SCALE[SINGER_COUNT] = {1.0, 1.0 / 1.15, 1.0 / 1.45}; // of the lengths, estimates
	constexpr double LUNG_RESISTANCE = 1.5e5; // Pa.s/m^3, the airways' resistance to a breath out

	// The folds at rest: Titze & Story, "Rules for controlling low-dimensional vocal fold models with muscle activation",
	// JASA 112, 2002. The child's are an estimate between the woman's and a newborn's.
	constexpr FoldAnatomy FOLDS[SINGER_COUNT] = {
		{0.016, 0.003, 0.002, 0.002, 0.004}, {0.010, 0.002, 0.0015, 0.0015, 0.003}, {0.008, 0.0018, 0.0013, 0.0013, 0.0026}};
	// The ventricular folds, 5 mm above: length and height after Bailly, Henrich Bernardoni, Muller, Rohlfs & Hess,
	// "Ventricular-fold dynamics in human phonation", JSLHR 57, 2014; the depth that moves is an estimate.
	constexpr FoldAnatomy VENTRICULAR[SINGER_COUNT] = {{0.016, 0.005, 0.003, 0.0015, 0.003}, {0.011, 0.0035, 0.0022, 0.0012, 0.0022}, {0.009, 0.003, 0.0018, 0.001, 0.0018}};
	constexpr double SPEECH_HZ[SINGER_COUNT] = {120.0, 190.0, 280.0}; // where the voice asks for the least pressure
}
