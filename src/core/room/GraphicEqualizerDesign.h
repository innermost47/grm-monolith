// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"
#include "models/bodies/BiquadCoefficients.hpp"

namespace instrument
{
	// Accurate cascade graphic equalizer (Valimaki & Liski 2017; design as given by Valimaki & Ramo 2019): one
	// modified Orfanidis band filter per octave, gains optimised by least squares over an interaction matrix so the
	// cascade meets the target at the band centres and between them. Runs on the solver thread, never on audio.
	class GraphicEqualizerDesign
	{
	public:
		// Log-spaced from the lowest band centre to a little beyond the highest, every band centre included (the
		// centres are octaves).
		static constexpr int DESIGN_POINTS = (ROOM_BANDS - 1) * GEQ_POINTS_PER_OCTAVE + 1 + GEQ_POINTS_ABOVE_TOP;
		using BandGains = double[ROOM_BANDS];
		using DesignGains = double[DESIGN_POINTS];
		using Sections = BiquadCoefficients[ROOM_EQ_SECTIONS]; // the band filters, then the high shelf

		static double designFrequency(int point);
		// The design point at a band's centre.
		static constexpr int bandPoint(int band) { return band * GEQ_POINTS_PER_OCTAVE; }
		// Sections whose cascade follows targetDb at the band centres (in between: interpolated in log frequency; beyond the top: held).
		static void design(const BandGains &targetDb, double sampleRate, Sections &out);
		// Sections whose cascade follows targetDb at every design point (a known curve between the centres).
		static void designAt(const DesignGains &targetDb, double sampleRate, Sections &out);
		// Sections plus a broadband gain (returned, dB) whose sum follows targetDb with the smallest error relative
		// to totalDb, the whole loss the line must meet: the T60 error weighting of Prawda, Valimaki & Schlecht
		// (DAFx 2019, eq. 13-14), since an error near 0 dB moves the reverberation time far more than one far below.
		static double designRelative(const DesignGains &targetDb, const DesignGains &totalDb, double sampleRate, Sections &out);
		// The cascade's magnitude in dB at a frequency.
		static double responseDb(const Sections &sections, double frequency, double sampleRate);

	private:
		static void sectionPointsDb(int section, double gainDb, double sampleRate, DesignGains &db);
		static double weightedResidual(const double *gains, bool freeBroadband, const DesignGains &target, const DesignGains &weights,
									   double sampleRate, DesignGains &residual);
		static double solve(const DesignGains &targetDb, const DesignGains &weights, bool freeBroadband, double sampleRate, Sections &out);
		static BiquadCoefficients sectionFilter(int section, double gainDb, double sampleRate);
		static BiquadCoefficients bandFilter(int band, double gainDb, double sampleRate);
		static BiquadCoefficients shelfFilter(double gainDb, double sampleRate);
		static double sectionDb(const BiquadCoefficients &c, double frequency, double sampleRate);
	};
}
