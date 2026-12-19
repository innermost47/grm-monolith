// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/topologies/VocalTractTopology.h"
#include <algorithm>
#include <cmath>
#include "core/CoreConstants.hpp"
#include "core/topologies/AirColumn.h"

namespace instrument
{
	namespace
	{
		// F1-F3 of American English vowels, mean of 33 men (Peterson & Barney, "Control methods used in a study
		// of the vowels", JASA 24, 1952): /a/ (father), /e/ (bet), /i/ (beet), /o/ (bought), /u/ (boot).
		// F4 and F5 are those of a uniform 17 cm tube closed at the glottis, (2n - 1) c / 4L (Fant, Acoustic
		// Theory of Speech Production, 1960).
		constexpr double VOWELS[VocalTractTopology::VOWEL_COUNT][VocalTractTopology::FORMANT_COUNT] = {
			{730.0, 1090.0, 2440.0, 3530.0, 4540.0},
			{530.0, 1840.0, 2480.0, 3530.0, 4540.0},
			{270.0, 2290.0, 3010.0, 3530.0, 4540.0},
			{570.0, 840.0, 2410.0, 3530.0, 4540.0},
			{300.0, 870.0, 2240.0, 3530.0, 4540.0}};
		// Formant bandwidth B = B0 + slope * F, about 50-200 Hz over the vowel range (Fant 1960; Hawks & Miller,
		// "A formant bandwidth estimation procedure for vowel synthesis", JASA 97, 1995).
		constexpr double BANDWIDTH_BASE_HZ = 50.0;
		constexpr double BANDWIDTH_SLOPE = 0.03;
		constexpr double TRACT_RADIUS = 0.01; // m, about 3 cm^2 cross-section
	}

	void VocalTractTopology::formants(double shape, double size, double out[FORMANT_COUNT])
	{
		const double position = std::clamp(shape, 0.0, 1.0) * (VOWEL_COUNT - 1);
		const int lower = std::min(static_cast<int>(position), VOWEL_COUNT - 2);
		const double t = position - lower;
		const double scale = REFERENCE_LENGTH / size;
		for (int k = 0; k < FORMANT_COUNT; ++k)
		{
			const double logF = (1.0 - t) * std::log(VOWELS[lower][k]) + t * std::log(VOWELS[lower + 1][k]);
			out[k] = std::exp(logF) * scale;
		}
	}

	// The lowest formant stands for the tract's "fundamental".
	double VocalTractTopology::fundamental(const BodyModuleParams &p) const
	{
		double f[FORMANT_COUNT];
		formants(p.shape, p.size, f);
		return f[0];
	}

	double VocalTractTopology::impedance(const BodyModuleParams &) const
	{
		return AirColumn::impedance(TRACT_RADIUS);
	}

	double VocalTractTopology::bandwidthHz(double frequency)
	{
		return BANDWIDTH_BASE_HZ + BANDWIDTH_SLOPE * frequency;
	}

	// Each formant is a resonance of the given bandwidth; the loss knob adds on top.
	double VocalTractTopology::computeModes(const BodyModuleParams &p, double f0, ModeBuffer &modes) const
	{
		double f[FORMANT_COUNT];
		formants(p.shape, p.size, f);
		for (int k = 0; k < FORMANT_COUNT; ++k)
		{
			const auto &voice = p.vocal;
			const double focused = f0 * std::clamp(p.harmonic, vocal::FIRST_PARTIAL, vocal::LAST_PARTIAL);
			const bool focus = p.exciter == ExciterVoice && voice.style == vocal::Overtone
				&& (k == 1 || (k == 2 && focused > vocal::MERGE_HZ));
			const double hz = focus ? focused * (k == 1 ? 1.0 : voice.formantSpacing) : f[k];
			modes.push({hz, 1.0, 1.0, focus ? voice.focusDecay : PI * bandwidthHz(hz)});
		}
		return AirColumn::mass(TRACT_RADIUS, p.size);
	}
}
