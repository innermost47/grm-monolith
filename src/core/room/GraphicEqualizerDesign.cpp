// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/room/GraphicEqualizerDesign.h"
#include <algorithm>
#include <cmath>
#include <complex>
#include <iterator>
#include <utility>

namespace instrument
{
	namespace
	{
		constexpr int DESIGN_POINTS = GraphicEqualizerDesign::DESIGN_POINTS;
		constexpr double NEGLIGIBLE_GAIN_DB = 1e-9;
		constexpr double SINGULAR_PIVOT = 1e-12;
		constexpr double JACOBIAN_STEP_DB = 0.01; // central difference of a section's response to its gain
		constexpr int MAX_STEP_HALVINGS = 12;

		// Unknowns: the section gains, then the broadband gain when it is free.
		constexpr int MAX_UNKNOWNS = ROOM_EQ_SECTIONS + 1;

		// Weighted least squares: solves (B^T W^2 B) g = B^T W^2 t by Gaussian elimination with partial pivoting.
		void weightedLeastSquares(const double (&b)[DESIGN_POINTS][MAX_UNKNOWNS], int unknowns, const double (&t)[DESIGN_POINTS],
								  const double (&w)[DESIGN_POINTS], double (&g)[MAX_UNKNOWNS])
		{
			double a[MAX_UNKNOWNS][MAX_UNKNOWNS + 1] = {};
			for (int i = 0; i < unknowns; ++i)
			{
				for (int k = 0; k < DESIGN_POINTS; ++k)
				{
					const double wb = w[k] * w[k] * b[k][i];
					for (int j = 0; j < unknowns; ++j)
						a[i][j] += wb * b[k][j];
					a[i][unknowns] += wb * t[k];
				}
			}
			for (int col = 0; col < unknowns; ++col)
			{
				int pivot = col;
				for (int row = col + 1; row < unknowns; ++row)
				{
					if (std::abs(a[row][col]) > std::abs(a[pivot][col]))
						pivot = row;
				}
				for (int j = 0; j <= unknowns; ++j)
					std::swap(a[col][j], a[pivot][j]);
				if (std::abs(a[col][col]) < SINGULAR_PIVOT)
					continue;
				for (int row = col + 1; row < unknowns; ++row)
				{
					const double factor = a[row][col] / a[col][col];
					for (int j = col; j <= unknowns; ++j)
						a[row][j] -= factor * a[col][j];
				}
			}
			for (int i = unknowns - 1; i >= 0; --i)
			{
				double sum = a[i][unknowns];
				for (int j = i + 1; j < unknowns; ++j)
					sum -= a[i][j] * g[j];
				// A band at or above Nyquist (sample rates below 32 kHz) has no filter: its column is empty.
				g[i] = std::abs(a[i][i]) < SINGULAR_PIVOT ? 0.0 : sum / a[i][i];
			}
		}
	}

	BiquadCoefficients GraphicEqualizerDesign::sectionFilter(int section, double gainDb, double sampleRate)
	{
		return section < ROOM_BANDS ? bandFilter(section, gainDb, sampleRate) : shelfFilter(gainDb, sampleRate);
	}

	// First-order high shelf, unity at DC, `gainDb` at Nyquist and half of it at the crossover: the analogue
	// (G s + sqrt(G) W) / (s + sqrt(G) W), bilinear-transformed with W = tan(wc / 2).
	BiquadCoefficients GraphicEqualizerDesign::shelfFilter(double gainDb, double sampleRate)
	{
		BiquadCoefficients c;
		if (std::abs(gainDb) < NEGLIGIBLE_GAIN_DB || GEQ_SHELF_CROSSOVER_HZ >= 0.5 * sampleRate)
			return c;
		const double g = std::pow(10.0, gainDb / DB_PER_AMPLITUDE_DECADE);
		const double k = std::sqrt(g) * std::tan(PI * GEQ_SHELF_CROSSOVER_HZ / sampleRate);
		c.b0 = (g + k) / (1.0 + k);
		c.b1 = (k - g) / (1.0 + k);
		c.b2 = 0.0;
		c.a1 = (k - 1.0) / (1.0 + k);
		c.a2 = 0.0;
		return c;
	}

	BiquadCoefficients GraphicEqualizerDesign::bandFilter(int band, double gainDb, double sampleRate)
	{
		BiquadCoefficients c;
		const double centre = ROOM_BAND_CENTRES_HZ[band];
		if (std::abs(gainDb) < NEGLIGIBLE_GAIN_DB || centre >= 0.5 * sampleRate)
			return c;
		const double wc = 2.0 * PI * centre / sampleRate;
		const double bandwidth = ROOM_BAND_WIDTH_RATIOS[band] * wc;
		const double g = std::pow(10.0, gainDb / DB_PER_AMPLITUDE_DECADE);
		const double gb = std::pow(10.0, GEQ_EDGE_GAIN_PROPORTION * gainDb / DB_PER_AMPLITUDE_DECADE);
		const double beta = std::sqrt(std::abs(gb * gb - 1.0) / std::abs(g * g - gb * gb)) * std::tan(0.5 * bandwidth);
		const double scale = (1.0 + g * beta) / (1.0 + beta);
		c.b0 = scale;
		c.b1 = scale * -2.0 * std::cos(wc) / (1.0 + g * beta);
		c.b2 = scale * (1.0 - g * beta) / (1.0 + g * beta);
		c.a1 = -2.0 * std::cos(wc) / (1.0 + beta);
		c.a2 = (1.0 - beta) / (1.0 + beta);
		return c;
	}

	double GraphicEqualizerDesign::sectionDb(const BiquadCoefficients &c, double frequency, double sampleRate)
	{
		const std::complex<double> z1 = std::polar(1.0, -2.0 * PI * frequency / sampleRate);
		const std::complex<double> z2 = z1 * z1;
		const auto h = (c.b0 + c.b1 * z1 + c.b2 * z2) / (1.0 + c.a1 * z1 + c.a2 * z2);
		return DB_PER_AMPLITUDE_DECADE * std::log10(std::abs(h));
	}

	double GraphicEqualizerDesign::responseDb(const Sections &sections, double frequency, double sampleRate)
	{
		double db = 0.0;
		for (const auto &s : sections)
			db += sectionDb(s, frequency, sampleRate);
		return db;
	}

	double GraphicEqualizerDesign::designFrequency(int k)
	{
		return ROOM_BAND_CENTRES_HZ[0] * std::exp2(static_cast<double>(k) / GEQ_POINTS_PER_OCTAVE);
	}

	void GraphicEqualizerDesign::design(const BandGains &targetDb, double sampleRate, Sections &out)
	{
		DesignGains target;
		for (int k = 0; k < DESIGN_POINTS; ++k)
		{
			const int band = std::min(k / GEQ_POINTS_PER_OCTAVE, ROOM_BANDS - 2);
			const double share = std::min(static_cast<double>(k - band * GEQ_POINTS_PER_OCTAVE) / GEQ_POINTS_PER_OCTAVE, 1.0);
			target[k] = targetDb[band] + share * (targetDb[band + 1] - targetDb[band]);
		}
		designAt(target, sampleRate, out);
	}

	void GraphicEqualizerDesign::designAt(const DesignGains &target, double sampleRate, Sections &out)
	{
		DesignGains unitWeights;
		for (double &w : unitWeights)
			w = 1.0;
		solve(target, unitWeights, false, sampleRate, out);
	}

	double GraphicEqualizerDesign::designRelative(const DesignGains &target, const DesignGains &totalDb, double sampleRate, Sections &out)
	{
		DesignGains weights;
		for (int k = 0; k < DESIGN_POINTS; ++k)
			weights[k] = 1.0 / std::abs(totalDb[k]);
		return solve(target, weights, true, sampleRate, out);
	}

	void GraphicEqualizerDesign::sectionPointsDb(int section, double gainDb, double sampleRate, DesignGains &db)
	{
		const auto filter = sectionFilter(section, gainDb, sampleRate);
		for (int k = 0; k < DESIGN_POINTS; ++k)
			db[k] = sectionDb(filter, designFrequency(k), sampleRate);
	}

	double GraphicEqualizerDesign::weightedResidual(const double *gains, bool freeBroadband, const DesignGains &target,
													const DesignGains &weights, double sampleRate, DesignGains &residual)
	{
		for (int k = 0; k < DESIGN_POINTS; ++k)
			residual[k] = target[k] - (freeBroadband ? gains[ROOM_EQ_SECTIONS] : 0.0);
		DesignGains db;
		for (int m = 0; m < ROOM_EQ_SECTIONS; ++m)
		{
			sectionPointsDb(m, gains[m], sampleRate, db);
			for (int k = 0; k < DESIGN_POINTS; ++k)
				residual[k] -= db[k];
		}
		double sum = 0.0;
		for (int k = 0; k < DESIGN_POINTS; ++k)
			sum += weights[k] * weights[k] * residual[k] * residual[k];
		return sum;
	}

	double GraphicEqualizerDesign::solve(const DesignGains &target, const DesignGains &pointWeights, bool freeBroadband, double sampleRate, Sections &out)
	{
		// A point at or above Nyquist does not exist at this sample rate.
		DesignGains weights;
		for (int k = 0; k < DESIGN_POINTS; ++k)
			weights[k] = designFrequency(k) < 0.5 * sampleRate ? pointWeights[k] : 0.0;
		const int unknowns = ROOM_EQ_SECTIONS + (freeBroadband ? 1 : 0);
		double gains[MAX_UNKNOWNS] = {};
		double jacobian[DESIGN_POINTS][MAX_UNKNOWNS] = {};
		if (freeBroadband)
		{
			for (auto &row : jacobian)
				row[ROOM_EQ_SECTIONS] = 1.0;
		}

		// First estimate (ACGE): every section's response at the prototype gain, per dB of gain.
		DesignGains up, down;
		for (int m = 0; m < ROOM_EQ_SECTIONS; ++m)
		{
			sectionPointsDb(m, GEQ_PROTOTYPE_GAIN_DB, sampleRate, up);
			for (int k = 0; k < DESIGN_POINTS; ++k)
				jacobian[k][m] = up[k] / GEQ_PROTOTYPE_GAIN_DB;
		}
		weightedLeastSquares(jacobian, unknowns, target, weights, gains);

		// Refinement (Gauss-Newton): the sections' responses are not proportional to their gains, so the error left
		// is solved again on the local slopes; a step is kept only when it lowers the weighted error.
		DesignGains residual;
		double error = weightedResidual(gains, freeBroadband, target, weights, sampleRate, residual);
		for (int iteration = 0; iteration < GEQ_ITERATIONS; ++iteration)
		{
			for (int m = 0; m < ROOM_EQ_SECTIONS; ++m)
			{
				sectionPointsDb(m, gains[m] + JACOBIAN_STEP_DB, sampleRate, up);
				sectionPointsDb(m, gains[m] - JACOBIAN_STEP_DB, sampleRate, down);
				for (int k = 0; k < DESIGN_POINTS; ++k)
					jacobian[k][m] = (up[k] - down[k]) / (2.0 * JACOBIAN_STEP_DB);
			}
			double step[MAX_UNKNOWNS] = {};
			weightedLeastSquares(jacobian, unknowns, residual, weights, step);
			bool improved = false;
			double scale = 1.0;
			for (int halving = 0; halving <= MAX_STEP_HALVINGS && !improved; ++halving, scale *= 0.5)
			{
				double trial[MAX_UNKNOWNS];
				for (int u = 0; u < MAX_UNKNOWNS; ++u)
					trial[u] = gains[u] + scale * step[u];
				DesignGains trialResidual;
				const double trialError = weightedResidual(trial, freeBroadband, target, weights, sampleRate, trialResidual);
				if (trialError < error)
				{
					std::copy(std::begin(trial), std::end(trial), std::begin(gains));
					std::copy(std::begin(trialResidual), std::end(trialResidual), std::begin(residual));
					error = trialError;
					improved = true;
				}
			}
			if (!improved)
				break;
		}
		for (int m = 0; m < ROOM_EQ_SECTIONS; ++m)
			out[m] = sectionFilter(m, gains[m], sampleRate);
		return freeBroadband ? gains[ROOM_EQ_SECTIONS] : 0.0;
	}
}
