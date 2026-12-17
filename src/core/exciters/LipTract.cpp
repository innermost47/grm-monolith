// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/exciters/LipTract.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include "grm.hpp"

namespace instrument
{
	namespace
	{
		using Tract = VocalTractTopology;
		using Branch = std::array<double, 3>;
		using Cavities = std::array<Branch, Tract::FORMANT_COUNT>;
		using Shapes = std::array<Cavities, Tract::VOWEL_COUNT>;

		// Series RLC cavities in parallel (Fletcher 2006). Fit each cavity to
		// Monolith's vowel landmarks and bandwidths instead of a fixed tongue.
		Branch solveBranch(double frequency)
		{
			grm::Network net;
			net.add_node("L", 1.0);
			net.add_node("C", 1.0);
			net.add_node("R", 1.0);
			net.add_log("resonance", {{"L", -0.5}, {"C", -0.5}}, std::log10(2.0 * PI * frequency), GRM_EXACT_SIGMA_DEX);
			net.add_log("bandwidth", {{"R", 1.0}, {"L", -1.0}}, std::log10(2.0 * PI * Tract::bandwidthHz(frequency)), GRM_EXACT_SIGMA_DEX);
			net.add_log("impedance", {{"L", 0.5}, {"C", -0.5}}, std::log10(LIPS_BRANCH_IMPEDANCE), GRM_EXACT_SIGMA_DEX);
			const auto result = net.solve();
			if (!result.converged)
				throw std::domain_error("Unsolved lip cavity");
			return {std::log(result["L"]), std::log(result["C"]), std::log(result["R"])};
		}

		const Shapes &shapes()
		{
			static const Shapes table = []
			{
				Shapes data{};
				for (int v = 0; v < Tract::VOWEL_COUNT; ++v)
				{
					double frequencies[Tract::FORMANT_COUNT];
					Tract::formants(static_cast<double>(v) / (Tract::VOWEL_COUNT - 1), Tract::REFERENCE_LENGTH, frequencies);
					for (int k = 0; k < Tract::FORMANT_COUNT; ++k)
						data[v][k] = solveBranch(frequencies[k]);
				}
				return data;
			}();
			return table;
		}
	}

	LipTract::LipTract()
	{
		// Build the shared GRM table during voice pool construction, never at note-on.
		(void)shapes();
	}

	void LipTract::reset()
	{
		std::fill_n(band, count, 0.0);
		std::fill_n(low, count, 0.0);
		std::fill_n(jetBand, count, 0.0);
		std::fill_n(jetLow, count, 0.0);
		lungState = past = 0.0;
	}

	void LipTract::tune(double vowel, double rate)
	{
		if (lastVowel == vowel && lastRate == rate)
			return;
		lastRate = rate;
		lastVowel = vowel;
		const double pos = std::clamp(vowel, 0.0, 1.0) * (Tract::VOWEL_COUNT - 1);
		const int v = std::min(static_cast<int>(pos), Tract::VOWEL_COUNT - 2);
		const auto &table = shapes();
		lungGain = LIPS_LUNG_RESISTANCE / (LIPS_LUNG_RESISTANCE + 2.0 * rate * LIPS_GLOTTAL_INERTANCE);
		double conductance = lungGain;
		for (int k = 0; k < count; ++k)
		{
			// Geometric interpolation keeps all three elements passive under modulation.
			const auto element = [&](int n)
			{
				const double a = table[v][k][n];
				return std::exp(a + (pos - v) * (table[v + 1][k][n] - a));
			};
			const double L = element(0), C = element(1), R = element(2);
			const double omega = 1.0 / std::sqrt(L * C);
			g[k] = std::tan(std::min(omega / (2.0 * rate), PI * MODE_NYQUIST_RATIO));
			loss[k] = R / (omega * L);
			weight[k] = LIPS_LUNG_RESISTANCE / (omega * L);
			inv[k] = 1.0 / (1.0 + g[k] * (g[k] + loss[k]));
			conductance += weight[k] * g[k] * inv[k];
		}
		resistance = 1.0 / conductance;
	}

	double LipTract::history()
	{
		// Trapezoidal branch currents for zero pressure. Their sum plus the
		// instantaneous conductance times pressure must equal the flow at the lips.
		past = (1.0 - lungGain) * lungState;
		for (int k = 0; k < count; ++k)
			past += weight[k] * (band[k] - g[k] * low[k]) * inv[k];
		return -impedance() * past;
	}

	void LipTract::advance(double flow)
	{
		const double pressure = resistance * (flow - past);
		lungState += 2.0 * lungGain * (pressure - lungState);
		for (int k = 0; k < count; ++k)
			step(k, pressure, band[k], low[k]);
	}

	double LipTract::step(int k, double pressure, double &current, double &charge) const
	{
		const double b = (current + g[k] * (pressure - charge)) * inv[k];
		current = 2.0 * b - current;
		charge += 2.0 * g[k] * b;
		return b;
	}

	// The same cavities colour the turbulent pressure upstream of the valve.
	// Use the resistive pressure R times branch flow, normalised at resonance.
	double LipTract::aspiration(double jet)
	{
		double pressure = 0.0;
		// Musical calibration: keep F1 and F2, roll the upper breath bands off
		// by 6 dB per successive mode so their wider bandwidth does not mask F2.
		constexpr double tilt[count] = {1.0, 1.0, 0.5, 0.25, 0.125};
		for (int k = 0; k < count; ++k)
			pressure += tilt[k] * loss[k] * step(k, jet, jetBand[k], jetLow[k]);
		return pressure;
	}
}
