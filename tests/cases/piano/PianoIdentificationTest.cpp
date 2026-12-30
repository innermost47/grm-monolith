// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/piano/PianoIdentificationTest.h"
#include <array>
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>
#include <vector>
#include "grm.hpp"
#include "core/engine/CoreConstants.hpp"
#include "core/piano/PianoScaleSolver.h"
#include "core/strings/StringIdentification.h"
#include "support/reference/ChengReference.hpp"
#include "support/reference/PianoReference.hpp"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		using namespace cheng;
		namespace scale = instrument::piano;

		bool identifyTones()
		{
			using namespace grmtest::piano;
			const double sigma = FLETCHER_STEP_HZ * std::sqrt(UNIFORM_VARIANCE);
			if (StringIdentification::identify({}) ||
				StringIdentification::identify({{1, 100, sigma}, {1, 100, sigma}}) ||
				StringIdentification::identify({{1, 100, sigma}, {2, 199, sigma}}) ||
				StringIdentification::identify({{1, 100, sigma}, {2, 201, 0}}) ||
				StringIdentification::identify({{1, 100, sigma}, {2, std::numeric_limits<double>::infinity(), sigma}}))
				return false;
			for (size_t j = 0; j < NOTES.size(); ++j)
			{
				std::vector<PartialMeasurement> peaks;
				for (size_t i = 0; i < FIT.size(); ++i)
					if (FIT[i])
						peaks.push_back({ORDERS[i], OBSERVED_HZ[j][i], sigma});
				const auto estimate = StringIdentification::identify(peaks);
				if (!estimate)
					return false;
				const auto &fit = *estimate;
				double error = 0.0, harmonic = 0.0;
				int count = 0;
				for (size_t i = 0; i < FIT.size(); ++i)
				{
					if (FIT[i])
						continue;
					const double n = ORDERS[i], hz = OBSERVED_HZ[j][i];
					const double base = n * fit.idealHz;
					const double predicted = base * std::sqrt(1.0 + n * n * fit.inharmonicity);
					error += CENTS_PER_OCTAVE * std::abs(std::log2(predicted / hz));
					harmonic += CENTS_PER_OCTAVE * std::abs(std::log2(n * IDEAL_HZ[j] / hz));
					++count;
				}
				std::printf("Inverse MIDI %d: ideal %.6f +/- %.6f Hz, B %.9g +/- %.9g, cost %.5f, held MAE %.4f vs %.4f cents\n",
					NOTES[j], fit.idealHz, fit.idealSigmaHz, fit.inharmonicity, fit.dispersionSigma, fit.cost, error / count, harmonic / count);
				if (!(error < harmonic))
					return false;
				for (auto &peak : peaks)
					peak.sigmaHz *= 2.0;
				const auto wider = StringIdentification::identify(peaks);
				if (!wider || std::abs(wider->dispersionSigma / fit.dispersionSigma - 2.0) > GOLDEN_TOLERANCE)
					return false;
			}
			// A round trip through two partials is an algebra check, separate
			// from the independent RWC and Fletcher comparisons.
			for (const auto &wire : PianoScaleSolver::reference())
			{
				const auto fit = StringIdentification::identify({{1, wire.firstHz, sigma}, {2, wire.secondHz, sigma}});
				if (!fit || std::abs(fit->inharmonicity / wire.inharmonicity - 1.0) > GOLDEN_TOLERANCE)
					return false;
			}
			return true;
		}

		// Treat each digitised vertex as one observation. Missing vertices
		// lie on a straight segment in the published log plot.
		bool compareScale()
		{
			const auto &wires = PianoScaleSolver::reference();
			const double sigma = std::sqrt(UNIFORM_VARIANCE) / TICKS_PER_DECADE;
			grm::Network network;
			std::array<int, scale::KEY_COUNT> ids{};
			std::array<std::string, scale::KEY_COUNT> labels{};
			int vertices = 0;
			for (size_t i = 0; i < wires.size(); ++i)
			{
				labels[i] = "key" + std::to_string(i + scale::FIRST_NOTE);
				ids[i] = network.add_node(labels[i], wires[i].inharmonicity);
			}
			for (size_t i = 0; i < wires.size(); ++i)
			{
				const auto &label = labels[i];
				if (ORDINATES[i] == MISSING)
				{
					if (i == 0 || i + 1 == wires.size())
						return false;
					network.add_log("segment " + label, {{label, 1.0}, {labels[i - 1], -0.5}, {labels[i + 1], -0.5}},
						0.0, GRM_EXACT_SIGMA_DEX);
					continue;
				}
				++vertices;
				network.add_log("ordinate " + label, {{label, 1.0}}, ORIGIN_DEX + ORDINATES[i] / TICKS_PER_DECADE, sigma);
			}
			const auto curve = network.solve();
			if (!curve.converged || vertices != VERTICES)
				return false;
			// Transfer fit on alternating actual vertices only. Neither the
			// withheld vertices nor the interpolations determine a multiplier.
			for (int group = 1; group <= scale::MAX_STRINGS; ++group)
			{
				grm::Network transfer;
				const int factor = transfer.add_node("factor", 1.0);
				int training = 0;
				for (size_t i = 0; i < wires.size(); ++i)
				{
					if (wires[i].response.strings != group || i % 2 || ORDINATES[i] == MISSING)
						continue;
					const double target = curve.values[ids[i]] / wires[i].inharmonicity;
					transfer.add_log(labels[i], {{"factor", 1.0}}, std::log10(target), sigma);
					++training;
				}
				const auto solution = transfer.solve();
				if (!solution.converged || !training)
					return false;
				const double multiplier = solution.values[factor];
				double raw = 0.0, corrected = 0.0, mean = 0.0;
				int held = 0;
				for (size_t i = 0; i < wires.size(); ++i)
				{
					const auto &wire = wires[i];
					if (wire.response.strings != group)
						continue;
					const double b = curve.values[ids[i]], spread = curve.sigma_dex[ids[i]];
					if (!(b > 0.0 && spread > 0.0 && spread <= sigma * (1.0 + GOLDEN_TOLERANCE)))
						return false;
					const double delta = std::log10(wire.inharmonicity / b);
					const double residual = delta + std::log10(multiplier);
					const auto octave = [](double x) { return std::sqrt((1.0 + 4.0 * x) / (1.0 + x)); };
					const double cents = CENTS_PER_OCTAVE * std::log2(octave(wire.inharmonicity) / octave(b));
					const bool interpolated = ORDINATES[i] == MISSING;
					std::printf("rwc,%d,%d,%s,%.10g,%.10g,%.8f,%.8f,%.8f,%.8f\n",
						static_cast<int>(i) + scale::FIRST_NOTE, group, interpolated ? "segment" : i % 2 ? "held" : "fit",
						wire.inharmonicity, b, spread, delta, residual, cents);
					if (interpolated || i % 2 == 0)
						continue;
					++held;
					mean += delta;
					raw += delta * delta;
					corrected += residual * residual;
				}
				if (!held || !std::isfinite(raw + corrected) ||
					std::abs(solution.sigma_dex[factor] * std::sqrt(static_cast<double>(training)) / sigma - 1.0) > GOLDEN_TOLERANCE)
					return false;
				if (std::abs(std::sqrt(raw / held) - RAW_RMS[group - 1]) > GOLDEN_TOLERANCE ||
					std::abs(std::sqrt(corrected / held) - TRANSFER_RMS[group - 1]) > GOLDEN_TOLERANCE)
					return false;
				std::printf("Group %d, fit %d, held %d, factor %.6f, log sigma %.6f dex, bias %.6f, held RMS %.6f -> %.6f dex\n",
					group, training, held, multiplier, solution.sigma_dex[factor], mean / held, std::sqrt(raw / held), std::sqrt(corrected / held));
			}
			return true;
		}
	}

	bool PianoIdentificationTest::run()
	{
		return identifyTones() && compareScale();
	}
}
