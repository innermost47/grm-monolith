// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/strings/PluckSolver.h"
#include <algorithm>
#include <cmath>
#include <iterator>
#include <stdexcept>
#include "core/engine/CoreConstants.hpp"
#include "core/bodies/MaterialLibrary.h"
#include "core/strings/PluckConstants.hpp"
#include "core/strings/StringSetConstants.hpp"
#include "grm.hpp"

namespace instrument
{
	SweepRates PluckSolver::sweep(double fastSeconds, double slowSeconds)
	{
		// Inverse contact intervals are sweep rates in string gaps per second.
		grm::Network network;
		network.add_node("fast", 1.0);
		network.add_node("slow", 1.0);
		network.add_log("fast crossing", {{"fast", -1.0}}, std::log10(fastSeconds), GRM_EXACT_SIGMA_DEX);
		network.add_log("slow crossing", {{"slow", -1.0}}, std::log10(slowSeconds), GRM_EXACT_SIGMA_DEX);
		const auto solved = network.solve();
		if (!solved.converged || !(solved.cost <= 1.0))
			throw std::domain_error("Unresolved sweep");
		return {solved["fast"], solved["slow"]};
	}

	PluckPlan PluckSolver::solve(int tool, int span, int footprint)
	{
		using namespace pluck;
		if (tool <= Classic || tool >= Count)
			return {};
		const auto length = courses::MM * SPANS[std::clamp(span, 0, static_cast<int>(std::size(SPANS)) - 1)];
		double width = courses::MM * (tool == Pad ? BLADE_WIDTH : 1.0);
		grm::Network net;
		net.add_node("m", FINGER_MASS);
		net.add_node("k", NAIL_STIFFNESS);
		net.add_node("release", PLUCK_RELEASE_SOFT_SECONDS);
		net.add_node("width", width);
		// First zero of the unloaded tip's free displacement.
		net.add_log("release time", {{"release", 2.0}, {"k", 1.0}, {"m", -1.0}},
			2.0 * std::log10(PI / 2.0), GRM_EXACT_SIGMA_DEX);
		if (tool < Mizrab)
		{
			net.add_log("finger inertia", {{"m", 1.0}}, std::log10(FINGER_MASS), GRM_EXACT_SIGMA_DEX);
			if (tool == Pad)
				net.add_log("soft roll", {{"release", 1.0}}, std::log10(PLUCK_RELEASE_SOFT_SECONDS), GRM_EXACT_SIGMA_DEX);
			else
				net.add_log("nail", {{"k", 1.0}}, std::log10(NAIL_STIFFNESS), GRM_EXACT_SIGMA_DEX);
		}
		else
		{
			const auto &material = MaterialLibrary::get(MATERIALS[tool - Mizrab]);
			const bool wire = tool == Mizrab;
			const double d = courses::MM * THICKNESS[tool - Mizrab];
			const double area = wire ? PI * d * d / 4.0 : BLADE_WIDTH * courses::MM * d;
			const double inertia = area * d * d / (wire ? 16.0 : 12.0);
			width = courses::MM * EDGE[tool - Mizrab];
			net.add_node("length", length);
			net.add_log("free span", {{"length", 1.0}}, std::log10(length), GRM_EXACT_SIGMA_DEX);
			net.add_log("tip inertia", {{"m", 1.0}, {"length", -1.0}},
				std::log10(TIP_MASS_RATIO * material.density * area), GRM_EXACT_SIGMA_DEX);
			net.add_log("cantilever", {{"k", 1.0}, {"length", 3.0}},
				std::log10(3.0 * material.young * inertia), GRM_EXACT_SIGMA_DEX);
		}
		if (footprint > 0 && footprint <= static_cast<int>(std::size(WIDTHS)))
			width = courses::MM * WIDTHS[footprint - 1];
		net.add_log("contact width", {{"width", 1.0}}, std::log10(width), GRM_EXACT_SIGMA_DEX);
		const auto result = net.solve();
		if (!result.converged || !(result.cost <= 1.0))
			throw std::domain_error("Unresolved plectrum");
		return {result["release"], result["width"], result["k"], result["m"]};
	}
}
