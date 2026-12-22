// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/topologies/VocalTractTopology.h"
#include <algorithm>
#include <cmath>
#include "core/CoreConstants.hpp"
#include "core/VocalConstants.hpp"
#include "core/topologies/AirColumn.h"

namespace instrument
{
	namespace
	{
		// F1-F3 of American English vowels, means of 33 men, 28 women and 15 children (Peterson & Barney, "Control
		// methods used in a study of the vowels", JASA 24, 1952): /a/ (father), /e/ (bet), /i/ (beet), /o/ (bought),
		// /u/ (boot). F4 and F5 are those of a uniform tube closed at the glottis, (2n - 1) c / 4L (Fant, Acoustic
		// Theory of Speech Production, 1960).
		constexpr double VOWELS[SINGER_COUNT][VocalTractTopology::VOWEL_COUNT][VocalTractTopology::FORMANT_COUNT] = {
			{{730.0, 1090.0, 2440.0, 3530.0, 4540.0},
			 {530.0, 1840.0, 2480.0, 3530.0, 4540.0},
			 {270.0, 2290.0, 3010.0, 3530.0, 4540.0},
			 {570.0, 840.0, 2410.0, 3530.0, 4540.0},
			 {300.0, 870.0, 2240.0, 3530.0, 4540.0}},
			{{850.0, 1220.0, 2810.0, 4257.0, 5473.0},
			 {610.0, 2330.0, 2990.0, 4257.0, 5473.0},
			 {310.0, 2790.0, 3310.0, 4257.0, 5473.0},
			 {590.0, 920.0, 2710.0, 4257.0, 5473.0},
			 {370.0, 950.0, 2670.0, 4257.0, 5473.0}},
			{{1030.0, 1370.0, 3170.0, 4802.0, 6174.0},
			 {690.0, 2610.0, 3570.0, 4802.0, 6174.0},
			 {370.0, 3200.0, 3730.0, 4802.0, 6174.0},
			 {680.0, 1060.0, 3180.0, 4802.0, 6174.0},
			 {430.0, 1170.0, 3260.0, 4802.0, 6174.0}}};
		// Formant bandwidth B = B0 + slope * F, about 50-200 Hz over the vowel range (Fant 1960; Hawks & Miller,
		// "A formant bandwidth estimation procedure for vowel synthesis", JASA 97, 1995).
		constexpr double BANDWIDTH_BASE_HZ = 50.0;
		constexpr double BANDWIDTH_SLOPE = 0.03;
		constexpr double TRACT_RADIUS = 0.01; // m, about 3 cm^2 cross-section
	}

	void VocalTractTopology::formants(double shape, double size, double out[FORMANT_COUNT], int singer)
	{
		const double position = std::clamp(shape, 0.0, 1.0) * (VOWEL_COUNT - 1);
		const int lower = std::min(static_cast<int>(position), VOWEL_COUNT - 2);
		const double t = position - lower;
		const auto &vowels = VOWELS[std::clamp(singer, 0, SINGER_COUNT - 1)];
		const double scale = vocal::TRACT_LENGTHS[std::clamp(singer, 0, SINGER_COUNT - 1)] / size;
		for (int k = 0; k < FORMANT_COUNT; ++k)
		{
			const double logF = (1.0 - t) * std::log(vowels[lower][k]) + t * std::log(vowels[lower + 1][k]);
			out[k] = std::exp(logF) * scale;
		}
	}

	bool VocalTractTopology::chained(const BodyModuleParams &p)
	{
		return p.geom == GEOM_VOCAL_TRACT && p.exciter == ExciterVoice && (p.vocal.style == vocal::Choir || p.vocal.style == vocal::Solo);
	}

	void VocalTractTopology::chain(const BodyModuleParams &p, double out[CHAIN_COUNT])
	{
		formants(p.shape, p.size, out, p.singer);
		for (int k = FORMANT_COUNT; k < CHAIN_COUNT; ++k)
			out[k] = (2 * k + 1) * SPEED_OF_SOUND / (4.0 * p.size);
	}

	// Residue of formant k in prod f_j^2 / (f_j^2 - f^2), the tube that lets the lowest frequencies through as they
	// are. Their signs alternate.
	double VocalTractTopology::chainWeight(const double (&f)[CHAIN_COUNT], int k)
	{
		double weight = f[k] * f[k] / (vocal::FLOW_REFERENCE_HZ * vocal::FLOW_REFERENCE_HZ);
		for (int j = 0; j < CHAIN_COUNT; ++j)
			if (j != k)
				weight *= f[j] * f[j] / (f[j] * f[j] - f[k] * f[k]);
		return weight;
	}

	// The lowest formant stands for the tract's "fundamental".
	double VocalTractTopology::fundamental(const BodyModuleParams &p) const
	{
		double f[FORMANT_COUNT];
		formants(p.shape, p.size, f, p.singer);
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
		if (chained(p))
		{
			double f[CHAIN_COUNT];
			chain(p, f);
			for (int k = 0; k < CHAIN_COUNT; ++k)
				modes.push({f[k], chainWeight(f, k), 1.0, PI * bandwidthHz(f[k])});
			return AirColumn::mass(TRACT_RADIUS, p.size);
		}
		double f[FORMANT_COUNT];
		formants(p.shape, p.size, f, p.singer);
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
