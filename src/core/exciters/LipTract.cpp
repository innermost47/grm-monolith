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
		using Tongue = std::array<Cavities, 3>; // open, constricted, Table I
		constexpr int oralCount = static_cast<int>(std::size(DIDJ_BRANCH_HZ));

		// Series RLC cavities in parallel (Fletcher 2006). Fit each cavity to
		// Monolith's vowel landmarks and bandwidths instead of a fixed tongue.
		Branch solveBranch(double frequency, double bandwidth, double diameter = DIDJ_NARROW_MM)
		{
			grm::Network net;
			net.add_node("L", 1.0);
			net.add_node("C", 1.0);
			net.add_node("R", 1.0);
			// Z scales inversely with duct area. Reference diameter is implicit for legacy vowels.
			const double areaRatio = diameter * diameter / (DIDJ_NARROW_MM * DIDJ_NARROW_MM);
			net.add_log("resonance", {{"L", -0.5}, {"C", -0.5}}, std::log10(2.0 * PI * frequency), GRM_EXACT_SIGMA_DEX);
			net.add_log("bandwidth", {{"R", 1.0}, {"L", -1.0}}, std::log10(2.0 * PI * bandwidth), GRM_EXACT_SIGMA_DEX);
			net.add_log("impedance", {{"L", 0.5}, {"C", -0.5}}, std::log10(LIPS_BRANCH_IMPEDANCE / areaRatio), GRM_EXACT_SIGMA_DEX);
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
						data[v][k] = solveBranch(frequencies[k], Tract::bandwidthHz(frequencies[k]));
				}
				return data;
			}();
			return table;
		}
		const Tongue &tongue()
		{
			static const Tongue table = []
			{
				Tongue data{};
				for (int k = 0; k < oralCount; ++k)
				{
					const double high = DIDJ_BRANCH_HZ[k];
					const double lower = high * DIDJ_FREQUENCY_RATIO;
					data[0][k] = solveBranch(lower, lower / DIDJ_BRANCH_Q, DIDJ_OPEN_MM);
					data[1][k] = solveBranch(lower, lower / DIDJ_BRANCH_Q);
					data[2][k] = solveBranch(high, high / DIDJ_BRANCH_Q);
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
		(void)tongue();
	}

	void LipTract::reset()
	{
		std::fill_n(band, count, 0.0);
		std::fill_n(low, count, 0.0);
		std::fill_n(jetBand, count, 0.0);
		std::fill_n(jetLow, count, 0.0);
		source = lungState = past = 0.0;
	}

	MouthCavities LipTract::cavities(double vowel, double mouth, bool didgeridoo)
	{
		static_assert(MouthCavities::CAPACITY >= count);
		MouthCavities result;
		result.count = didgeridoo ? oralCount : count;
		const int last = didgeridoo ? static_cast<int>(tongue().size()) - 1 : Tract::VOWEL_COUNT - 1;
		const double pos = std::clamp(vowel, 0.0, 1.0) * last;
		const int v = std::min(static_cast<int>(pos), last - 1);
		const auto *table = didgeridoo ? tongue().data() : shapes().data();
		// Acoustic compliance is proportional to the enclosed air volume. The narrow passage keeps its inertance.
		const double volume = std::pow(LIPS_MOUTH_VOLUME_SPAN, 2.0 * std::clamp(mouth, 0.0, 1.0) - 1.0);
		for (int k = 0; k < result.count; ++k)
		{
			// Geometric interpolation keeps all three elements passive under modulation.
			const auto element = [&](int n)
			{
				const double a = table[v][k][n];
				return std::exp(a + (pos - v) * (table[v + 1][k][n] - a));
			};
			result.inertance[k] = element(0);
			result.compliance[k] = element(1) * volume;
			result.resistance[k] = element(2);
		}
		return result;
	}

	void LipTract::tune(double vowel, double rate, bool didgeridoo, double mouth)
	{
		const int branches = didgeridoo ? oralCount : count;
		if (active != branches)
		{
			reset();
			active = branches;
			lastRate = 0.0;
		}
		if (lastVowel == vowel && lastRate == rate && lastMouth == mouth)
			return;
		lastRate = rate;
		lastVowel = vowel;
		lastMouth = mouth;
		const auto mouthCavities = cavities(vowel, mouth, didgeridoo);
		lungGain = LIPS_LUNG_RESISTANCE / (LIPS_LUNG_RESISTANCE + 2.0 * rate * LIPS_GLOTTAL_INERTANCE);
		double conductance = lungGain;
		for (int k = 0; k < active; ++k)
		{
			const double L = mouthCavities.inertance[k], C = mouthCavities.compliance[k], R = mouthCavities.resistance[k];
			const double omega = 1.0 / std::sqrt(L * C);
			g[k] = std::tan(std::min(omega / (2.0 * rate), PI * MODE_NYQUIST_RATIO));
			loss[k] = R / (omega * L);
			weight[k] = LIPS_LUNG_RESISTANCE / (omega * L);
			inv[k] = 1.0 / (1.0 + g[k] * (g[k] + loss[k]));
			conductance += weight[k] * g[k] * inv[k];
		}
		resistance = 1.0 / conductance;
	}

	double LipTract::history(double sourcePressure)
	{
		// Trapezoidal branch currents for zero pressure. Their sum plus the
		// instantaneous conductance times pressure must equal the flow at the lips.
		// A pressure source behind the series RL branch contributes current
		// before the lip solve. Use the same drop when advancing that branch.
		source = sourcePressure / LIPS_TRACT_GAIN;
		past = (1.0 - lungGain) * lungState + lungGain * source;
		for (int k = 0; k < active; ++k)
			past += weight[k] * (band[k] - g[k] * low[k]) * inv[k];
		return -impedance() * past;
	}

	void LipTract::advance(double flow)
	{
		const double pressure = resistance * (flow - past);
		lungState += 2.0 * lungGain * (pressure + source - lungState);
		for (int k = 0; k < active; ++k)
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
		for (int k = 0; k < active; ++k)
			pressure += tilt[k] * loss[k] * step(k, jet, jetBand[k], jetLow[k]);
		return pressure;
	}
}
