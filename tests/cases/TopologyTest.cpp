// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/TopologyTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
#include "core/CoreConstants.hpp"
#include "core/MaterialLibrary.h"
#include "core/NetworkSolver.h"
#include "core/ParameterRegistry.h"
#include "core/topologies/TopologyRegistry.h"
#include "core/topologies/VocalTractTopology.h"

namespace grmtest
{
	namespace
	{
		constexpr double F0 = 110.0;

		instrument::BodyModuleParams body(int geom, int material, double shape)
		{
			instrument::BodyModuleParams p;
			p.geom = geom;
			p.material = material;
			p.shape = shape;
			const auto &m = instrument::MaterialLibrary::get(material);
			p.density = m.density;
			p.young = m.young;
			p.poisson = m.poisson;
			return p;
		}

		std::vector<double> ratios(const instrument::BodyModuleParams &p)
		{
			instrument::ModeBuffer modes;
			instrument::TopologyRegistry::forGeometry(p.geom)->computeModes(p, F0, modes);
			std::vector<double> f;
			for (const auto &m : modes)
				f.push_back(m.f / F0);
			std::sort(f.begin(), f.end());
			return f;
		}

		bool near(double value, double expected, double relative)
		{
			return std::abs(value - expected) <= relative * std::abs(expected);
		}

		bool expectRatios(const char *label, const std::vector<double> &actual, const std::vector<double> &expected, double relative)
		{
			bool ok = actual.size() >= expected.size();
			for (size_t i = 0; ok && i < expected.size(); ++i)
				ok = near(actual[i], expected[i], relative);
			std::printf("[%s] %-46s", ok ? "PASS" : "FAIL", label);
			for (size_t i = 0; i < expected.size() && i < actual.size(); ++i)
				std::printf(" %.3f", actual[i]);
			std::printf("\n");
			return ok;
		}
	}

	bool TopologyTest::run()
	{
		using namespace instrument;
		bool ok = true;

		{
			auto p = body(GEOM_STRING, MATERIAL_STEEL, 0.0);
			const double length = std::sqrt(p.tension / (p.density * PI * p.thickness * p.thickness / 4.0)) / (2.0 * F0);
			const double d2 = p.thickness * p.thickness;
			const double b = PI * PI * PI * p.young * d2 * d2 / (64.0 * p.tension * length * length);
			ok &= expectRatios("stiff string (Fletcher 1964)", ratios(p),
							   {1.0, 2.0 * std::sqrt((1 + 4 * b) / (1 + b)), 3.0 * std::sqrt((1 + 9 * b) / (1 + b))}, 1e-9);
		}
		ok &= expectRatios("ideal membrane: Bessel zeros (A&S 9.5)", ratios(body(GEOM_MEMBRANE, MATERIAL_MYLAR, 0.5)),
						   {1.0, 3.8317 / 2.4048, 5.1356 / 2.4048, 5.5201 / 2.4048, 6.3802 / 2.4048}, 1e-6);
		ok &= expectRatios("dense membrane: Weyl sqrt(k) (0.1 sound)", ratios(body(GEOM_MEMBRANE, MATERIAL_MYLAR, 0.0)),
						   {1.0, std::sqrt(2.0), std::sqrt(3.0), 2.0}, 1e-9);
		ok &= expectRatios("free-free bar (F&R 2.15)", ratios(body(GEOM_BAR, MATERIAL_ROSEWOOD, 0.0)), {1.0, 2.7565, 5.4039}, 1e-3);
		ok &= expectRatios("undercut marimba bar 1:4:10 (Bork 1995)", ratios(body(GEOM_BAR, MATERIAL_ROSEWOOD, 1.0)), {1.0, 4.0, 10.0}, 1e-9);
		ok &= expectRatios("square Kirchhoff plate (Leissa 1969)", ratios(body(GEOM_PLATE, MATERIAL_STEEL, 0.0)), {1.0, 2.5, 2.5, 4.0}, 1e-9);
		ok &= expectRatios("church bell partials (Rossing & Perrin 1987)", ratios(body(GEOM_BELL, MATERIAL_BELL_BRONZE, 1.0)),
						   {0.5, 1.0, 1.2, 1.5, 2.0, 2.5, 2.667, 3.0, 4.0}, 1e-9);
		ok &= expectRatios("open tube: all harmonics", ratios(body(GEOM_OPEN_TUBE, MATERIAL_STEEL, 0.0)), {1.0, 2.0, 3.0, 4.0}, 1e-9);
		ok &= expectRatios("closed tube: odd harmonics", ratios(body(GEOM_CLOSED_TUBE, MATERIAL_STEEL, 0.0)), {1.0, 3.0, 5.0, 7.0}, 1e-9);
		ok &= expectRatios("cone, small taper: towards all harmonics", ratios(body(GEOM_CONE, MATERIAL_STEEL, 0.0)), {1.0, 2.0}, 0.1);
		ok &= expectRatios("cone, large taper: towards odd harmonics", ratios(body(GEOM_CONE, MATERIAL_STEEL, 1.0)), {1.0, 3.0}, 0.1);

		{
			double f[VocalTractTopology::FORMANT_COUNT];
			VocalTractTopology::formants(0.0, 0.17, f);
			const bool a = near(f[0], 730.0, 1e-9) && near(f[1], 1090.0, 1e-9) && near(f[2], 2440.0, 1e-9);
			VocalTractTopology::formants(0.5, 0.17, f);
			const bool i = near(f[0], 270.0, 1e-9) && near(f[1], 2290.0, 1e-9) && near(f[2], 3010.0, 1e-9);
			VocalTractTopology::formants(0.5, 0.17 / 1.2, f);
			const bool scaled = near(f[1], 2290.0 * 1.2, 1e-9);
			std::printf("[%s] vowel formants /a/, /i/ (Peterson & Barney 1952), tract scaling\n", a && i && scaled ? "PASS" : "FAIL");
			ok &= a && i && scaled;
		}

		// The GRM solution must agree with the bodies' own laws (the material spread does not move a pinned body).
		bool grm = true;
		for (int g = GEOM_STRING; g < GEOM_COUNT; ++g)
		{
			auto settings = ParameterRegistry::defaults();
			settings.values["m1_geom"] = static_cast<float>(g);
			Model model;
			if (!NetworkSolver::solve(settings, 48000.0, model))
			{
				grm = false;
				continue;
			}
			const auto &m = model.modules[0];
			const auto *topology = TopologyRegistry::forGeometry(g);
			const bool agrees = near(m.physicalF0, topology->fundamental(m), 1e-6) && near(m.impedance, topology->impedance(m), 1e-6);
			if (!agrees)
				std::printf("      body %d: GRM f1 %.6g Hz Z %.6g, law f1 %.6g Hz Z %.6g\n", g, m.physicalF0, m.impedance,
							topology->fundamental(m), topology->impedance(m));
			grm &= agrees;
		}
		std::printf("[%s] GRM fundamental and impedance agree with every body's laws\n", grm ? "PASS" : "FAIL");
		ok &= grm;

		return ok;
	}
}
