// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace grmtest
{
	// Statistics of the steady-state level of band noise at one listening position in a reverberant field. The
	// room's frequency response is correlated over Schroeder's autocorrelation rho(df) = 1 / (1 + (df T60 / 2.2)^2)
	// (as given by Lubman, NBS Technical Note 841, 1974, eq. 12): averaged over a band of statistical bandwidth B,
	// the squared pressure keeps a relative variance 2 atan(X) / X - ln(1 + X^2) / X^2, X = B T60 / 2.2. Its level
	// is that of a gamma variable: the pure tone (variance 1) gives Schroeder's 5.57 dB, verified by Lubman (p. 5).
	class LevelStatistics
	{
	public:
		// (integral of W)^2 / integral of W^2, W the power response of a band-pass applied twice.
		static double statisticalBandwidth(double sampleRate, double centreHz, double q);
		// Relative variance of the band's squared pressure at one position.
		static double relativeVariance(double bandwidthHz, double reverbTime);
		// Standard deviation (dB) of the level of a mean-square estimate with this relative variance.
		static double levelDeviationDb(double relativeVariance);
	};
}
