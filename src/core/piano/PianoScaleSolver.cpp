// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/piano/PianoScaleSolver.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include "grm.hpp"
#include "core/bodies/MaterialLibrary.h"
#include "core/piano/HammerSolver.h"
#include "core/bodies/NoteMapSolver.h"
#include "core/bodies/NoteScaling.h"
#include "core/tuning/Tuning.h"
#include "core/bodies/topologies/StringTopology.h"

namespace instrument
{
	namespace
	{
		using namespace piano;

		// One fixed partial supplies the boundary condition. Solve the other partial,
		// tension, dispersion, winding load and the two terms of the modal loss law.
		PianoString solveKey(int key, double target, bool constrainSecond, const BodyModuleParams &neutral)
		{
			const auto &wire = WIRES[key];
			const double length = wire.lengthMm * MILLI;
			const double diameter = wire.coreMm * MILLI;
			const double steel = STEEL_DENSITY * PI * diameter * diameter / 4.0;
			const bool wound = wire.innerMm > 0.0;
			const double mu = wound ? wire.gramsPerMetre * MILLI : steel;
			const double bending = StringTopology::bendingForce(neutral.young, diameter, length);
			const double equalHz = Tuning::noteFrequency(FIRST_NOTE + key);

			grm::Network net;
			const int tension = net.add_node("T", wire.tensionN);
			const int density = net.add_node("mu", mu, false, true);
			if (wound)
			{
				net.add_node("winding", mu);
				net.add_sum("mass balance", {{"mu", 1.0}, {"winding", -1.0}}, steel, mu * GRM_EXACT_SIGMA_DEX);
			}
			net.add_node("B", bending / wire.tensionN);
			net.add_log("bending", {{"B", 1.0}, {"T", 1.0}}, std::log10(bending), GRM_EXACT_SIGMA_DEX);

			auto partial = [&](int n, const char *name, bool fixed)
			{
				const int f = net.add_node(name, fixed ? target : n * equalHz, false, fixed);
				net.add_fn(std::string("partial ") + name, {name, "T", "mu"}, [=](const grm::Values &v)
				{
					const double hz = n * std::sqrt((v[tension] + n * n * bending) / v[density]) / (2.0 * length);
					return std::log10(v[f] / hz);
				}, GRM_EXACT_SIGMA_DEX);
			};
			partial(1, "first", !constrainSecond);
			partial(2, "second", constrainSecond);

			// A circular wire with fixed supports has equal transverse eigenfrequencies.
			// The axial wave loads the full winding mass but stretches only the core
			// (Bank & Sujbert, DAFx 2004, section 2). Radiation is a separate problem.
			net.add_node("horizontal", equalHz);
			net.add_log("round core", {{"horizontal", 1.0}, {"first", -1.0}}, 0.0, GRM_EXACT_SIGMA_DEX);
			const double axial = neutral.young * PI * diameter * diameter / 4.0;
			const double axialTerm = axial / (4.0 * length * length);
			net.add_node("longitudinal", std::sqrt(axialTerm / mu));
			net.add_log("axial wave", {{"longitudinal", 2.0}, {"mu", 1.0}}, std::log10(axialTerm), GRM_EXACT_SIGMA_DEX);

			auto loss = [&](const char *name, double slope, double offset)
			{
				const int rate = net.add_node(name, slope * equalHz + offset);
				net.add_sum(std::string("loss ") + name, {{name, 1.0}, {"first", -slope}}, offset,
							GRM_EXACT_SIGMA_DEX * (slope * equalHz + offset));
				return rate;
			};
			const int linear = loss("b1", LOSS_LINEAR, LOSS_OFFSET);
			loss("b2", LOSS_SLOPE, LOSS_INTERCEPT);
			// At a weakly yielding termination the amplitude loss is Y T / L.
			// The measured single-wire rate already includes this path. Limit
			// the shared part to b1, retaining the positive curvature loss.
			const int strings = key < SINGLE_KEYS ? 1 : key < WOUND_KEYS ? 2 : MAX_STRINGS;
			{
				const int uncapped = net.add_node("radiation", BRIDGE_MOBILITY * wire.tensionN / length);
				net.add_log("termination", {{"radiation", 1.0}, {"T", -1.0}},
							std::log10(BRIDGE_MOBILITY / length), GRM_EXACT_SIGMA_DEX);
				const int shared = net.add_node("shared", LOSS_LINEAR * equalHz + LOSS_OFFSET);
				net.add_fn("loss partition", {"shared", "radiation", "b1"}, [=](const grm::Values &v)
				{
					const double b1 = v[linear];
					return std::log10(v[shared] / std::min(v[uncapped], b1));
				}, GRM_EXACT_SIGMA_DEX);
			}
			if (strings > 1)
			{
				net.add_node("edge", 1.0);
				net.add_log("symmetric unison", {{"edge", 2.0}},
							UNISON_SPAN_CENTS * std::log10(2.0) / CENTS_PER_OCTAVE, GRM_EXACT_SIGMA_DEX);
			}
			const auto solved = net.solve();
			if (!solved.converged || !std::isfinite(solved.cost) || solved.cost > 1.0)
				throw std::domain_error("Piano scale: unsatisfied GRM relations on key " + std::to_string(key + 1));

			double baseB;
			const double baseMass = StringTopology::modalProperties(neutral, equalHz, baseB);
			PianoResponse response{mu * length / baseMass, solved["B"] / baseB, solved["first"] / equalHz,
										 solved["b1"], solved["b2"] * PI * PI / (length * length)};
			response.hammer = HammerSolver::solve(key, length);
			response.strings = strings;
			response.lengthRatio = length * StringTopology::linearDensity(neutral) / baseMass;
			response.sharedDecay = std::min(response.decay, solved["shared"]);
			if (strings > 1)
				response.halfSpan = solved["edge"];
			return {length, diameter, mu, wound ? solved["winding"] : 0.0, solved["T"], solved["B"],
					solved["first"], solved["second"], wire.strikeMm / wire.lengthMm,
					solved["horizontal"], solved["longitudinal"], response};
		}

		PianoScale solveScale()
		{
			BodyModuleParams neutral;
			neutral.geom = GEOM_STRING;
			neutral.size = DEFAULT_BODY_SIZE;
			neutral.thickness = DEFAULT_BODY_THICKNESS;
			neutral.tension = DEFAULT_BODY_TENSION;
			const auto &steel = MaterialLibrary::get(MATERIAL_STEEL);
			neutral.density = steel.density;
			neutral.young = steel.young;
			NoteMap map;
			NoteMapSolver::solve(StringTopology{}, neutral, map);
			PianoScale scale{};
			auto solve = [&](int key, double target, bool second)
			{
				const double hz = Tuning::noteFrequency(FIRST_NOTE + key);
				scale[key] = solveKey(key, target, second, NoteScaling::apply(neutral, map, hz));
			};

			constexpr int anchor = A4_MIDI_NOTE - FIRST_NOTE;
			solve(anchor, A4_FREQUENCY, false);
			const double octave = scale[anchor].secondHz / A4_FREQUENCY;
			for (int k = 1; k < OCTAVE_SEMITONES; ++k)
				solve(anchor + k, A4_FREQUENCY * std::pow(octave, k / SEMITONES_PER_OCTAVE), false);
			for (int k = anchor + OCTAVE_SEMITONES; k < KEY_COUNT; ++k)
				solve(k, scale[k - OCTAVE_SEMITONES].secondHz, false);
			for (int k = anchor - 1; k >= 0; --k)
				solve(k, scale[k + OCTAVE_SEMITONES].firstHz, true);
			// Use one velocity calibration for the entire piano. Per-key mass compensation
			// would cancel the inverse mass in the force response.
			const double referenceMass = scale[anchor].linearDensity * scale[anchor].length;
			for (auto &wire : scale)
				wire.response.gainRatio = referenceMass / (wire.linearDensity * wire.length);
			return scale;
		}
	}

	const PianoScale &PianoScaleSolver::reference()
	{
		static const auto scale = solveScale();
		return scale;
	}
}
