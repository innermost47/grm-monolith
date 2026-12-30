// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/bodies/topologies/VocalTractTopology.h"
#include <algorithm>
#include <cmath>
#include "core/engine/CoreConstants.hpp"
#include "core/winds/VocalConstants.hpp"
#include "core/bodies/topologies/AirColumn.h"
#include "core/player/voice/Articulators.h"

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

	bool VocalTractTopology::sung(const BodyModuleParams &p)
	{
		return p.geom == GEOM_VOCAL_TRACT && p.exciter == ExciterVoice && p.vocal.style != vocal::Legacy;
	}

	AirwayModes VocalTractTopology::airway(const BodyModuleParams &p, double note)
	{
		return p.airway != nullptr ? *p.airway : Articulators::settled(p, note);
	}

	// The lowest formant stands for the tract's "fundamental".
	double VocalTractTopology::fundamental(const BodyModuleParams &p) const
	{
		return airway(p, 0.0).hz[0];
	}

	double VocalTractTopology::impedance(const BodyModuleParams &) const
	{
		return AirColumn::impedance(TRACT_RADIUS);
	}

	double VocalTractTopology::outputGain()
	{
		static const double gain = AirColumn::mass(TRACT_RADIUS, REFERENCE_LENGTH) / OUTPUT_REFERENCE_MASS;
		return gain;
	}

	double VocalTractTopology::bandwidthHz(double frequency)
	{
		return BANDWIDTH_BASE_HZ + BANDWIDTH_SLOPE * frequency;
	}

	// Sung, the resonances of the singer's own airway. Otherwise formants of the given bandwidth. The loss knob adds on top.
	double VocalTractTopology::computeModes(const BodyModuleParams &p, double f0, ModeBuffer &modes) const
	{
		const auto air = airway(p, f0);
		if (sung(p))
		{
			for (int k = 0; k < air.count; ++k)
			{
				RawMode mode{air.hz[k], air.glottis[k] / vocal::FLOW_COUPLING, air.radiated[k] / vocal::LIP_COUPLING, air.decay[k]};
				mode.at_s = air.velum[k] / vocal::FLOW_COUPLING;
				modes.push(mode);
			}
			return AirColumn::mass(TRACT_RADIUS, p.size);
		}
		for (int k = 0; k < FORMANT_COUNT; ++k)
			modes.push({air.hz[k], 1.0, 1.0, PI * bandwidthHz(air.hz[k])});
		return AirColumn::mass(TRACT_RADIUS, p.size);
	}
}
