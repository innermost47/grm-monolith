// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/bodies/BodySolver.h"
#include <algorithm>
#include <cmath>
#include <complex>
#include <deque>
#include <iterator>
#include <mutex>
#include <stdexcept>
#include <utility>
#include <vector>
#include "core/bodies/BodyConstants.hpp"
#include "core/engine/CoreConstants.hpp"
#include "core/strings/bridge/TableModes.h"
#include "grm.hpp"
#include "models/strings/TableMode.hpp"

namespace instrument
{
	namespace
	{
		grm::Result settled(grm::Network &network, const char *what)
		{
			auto result = network.solve();
			if (!result.converged || !(result.cost <= 1.0))
				throw std::domain_error(what);
			return result;
		}

		// A quantity that is a product of powers of others.
		auto relationsOf(grm::Network &n)
		{
			return [&n](const std::string &name, double guess, const std::vector<std::pair<std::string, double>> &of, double factor)
			{
				n.add_node(name, guess);
				std::vector<std::pair<std::string, double>> terms{{name, 1.0}};
				for (const auto &[node, power] : of)
					terms.emplace_back(node, -power);
				n.add_log(name, terms, std::log10(factor), GRM_EXACT_SIGMA_DEX);
			};
		}

		const BodyShape &shapeOf(const BodyDesign &design)
		{
			if (!body::known(design.kind))
				throw std::domain_error("a body nobody builds");
			return body::SHAPES[design.kind];
		}

		// The modes of the bare table, each with what the bridge, the air and the listener know of it.
		std::vector<TableMode> bareTable(const BodyDesign &design, const TablePlate &plate, const TableModes &table)
		{
			const auto &shape = body::bridgeOf(design.kind, design.carrier);
			// Pressed evenly over the length of its feet, which stand on the table where it still moves.
			const double seat = std::clamp(shapeOf(design).seat + design.seat * plate.along, 0.5 * shape.foot - plate.along, plate.along - 0.5 * shape.foot);
			const double foot = std::min(0.5 * shape.feet, 0.9 * plate.across);
			constexpr double GAUSS = 0.7745966692414834, SIDE = 5.0 / 18.0, MIDDLE = 8.0 / 18.0;
			const auto pressed = [&](int mode, double x)
			{
				return SIDE * (table.at(mode, x, seat - 0.5 * GAUSS * shape.foot) + table.at(mode, x, seat + 0.5 * GAUSS * shape.foot)) +
					   MIDDLE * table.at(mode, x, seat);
			};
			const double kx = std::sin(body::LISTENING_TILT) * std::cos(body::LISTENING_TURN), ky = std::sin(body::LISTENING_TILT) * std::sin(body::LISTENING_TURN);
			std::vector<TableMode> modes;
			for (int k = 0; k < table.count() && static_cast<int>(modes.size()) < board::CAPACITY; ++k)
			{
				const double wave = std::sqrt(std::max(table.squared(k), 0.0)) / SPEED_OF_SOUND;
				if (wave * SPEED_OF_SOUND >= 2.0 * PI * body::HIGHEST_HZ)
					break;
				modes.push_back({k, table.squared(k), 0.5 * ((1.0 + shape.lean) * pressed(k, foot) + (1.0 - shape.lean) * pressed(k, -foot)), table.flow(k),
								 table.towards(k, wave * kx, wave * ky)});
			}
			return modes;
		}
	}

	namespace
	{
		BodyResponse responseOf(const Soundboard &body)
		{
			BodyResponse out;
			for (int p = 0; p < BodyResponse::POINTS; ++p)
			{
				const double w = 2.0 * PI * BodyResponse::hzOf(p);
				std::complex<double> sum;
				for (int k = 0; k < body.count; ++k)
				{
					const double own = 2.0 * PI * body.frequency[k];
					sum += body.port[k] * body.pressure[k] * w * w / std::complex<double>(own * own - w * w, 2.0 * body.loss[k] * w);
				}
				out.pressure[p] = static_cast<float>(std::abs(sum));
			}
			return out;
		}
	}

	TablePlate BodySolver::plate(const BodyDesign &design)
	{
		const auto &shape = shapeOf(design);
		const auto &wood = TableWoods::get(design.wood);
		const double free = design.width - 2.0 * shape.rim;
		if (!(free > 0.0) || !(design.thickness > 0.0) || !(design.depth > 0.0))
			throw std::domain_error("a table without a size");
		const double braces = wood.skin() ? 1.0 : shape.braces; // nothing is glued under a skin
		const double held = 1.0 - wood.poisson * wood.poisson * wood.across / wood.along;

		grm::Network n;
		const auto relation = relationsOf(n);
		n.add_node("width", free, false, true);
		n.add_node("thickness", design.thickness, false, true);
		n.add_node("density", wood.density, false, true);
		n.add_node("youngAlong", wood.along, false, true);
		n.add_node("youngAcross", wood.across, false, true);
		n.add_node("shear", wood.shear, false, true);
		n.add_node("depth", design.depth, false, true);
		relation("halfAcross", 0.5 * free, {{"width", 1.0}}, 0.5);
		relation("halfAlong", 0.5 * free * shape.length, {{"halfAcross", 1.0}}, shape.length);
		relation("surfaceMass", wood.density * design.thickness, {{"density", 1.0}, {"thickness", 1.0}}, 1.0);
		relation("bendAlong", 10.0, {{"youngAlong", 1.0}, {"thickness", 3.0}}, braces / (12.0 * held));
		relation("bendAcross", 1.0, {{"youngAcross", 1.0}, {"thickness", 3.0}}, braces / (12.0 * held));
		relation("bendBoth", 1.0, {{"bendAcross", 1.0}}, wood.poisson);
		relation("twist", 1.0, {{"shear", 1.0}, {"thickness", 3.0}}, braces / 12.0);
		relation("stretchAlong", 1e-8, {{"youngAlong", -1.0}, {"thickness", -1.0}}, 1.0);
		relation("stretchAcross", 1e-7, {{"youngAcross", -1.0}, {"thickness", -1.0}}, 1.0);
		relation("stretchBoth", 1e-8, {{"stretchAlong", 1.0}}, wood.poisson);
		relation("sheared", 1e-7, {{"shear", -1.0}, {"thickness", -1.0}}, 1.0);
		relation("volume", 0.01, {{"halfAcross", 1.0}, {"halfAlong", 1.0}, {"depth", 1.0}}, PI * shape.bowl);
		relation("airSpring", 1e7, {{"volume", -1.0}}, AIR_DENSITY * SPEED_OF_SOUND * SPEED_OF_SOUND);
		const bool arched = !wood.skin() && design.arch > 0.0;
		if (arched)
		{
			n.add_node("arch", design.arch, false, true);
			relation("curveAcross", 1.0, {{"arch", 1.0}, {"halfAcross", -2.0}}, 2.0);
			if (!shape.rolled)
				relation("curveAlong", 1.0, {{"arch", 1.0}, {"halfAlong", -2.0}}, 2.0);
		}
		const double hole = std::min(design.hole, body::WIDEST_HOLE * 0.5 * free * std::min(1.0, shape.length));
		if (hole > 0.0)
		{
			// A plug of air as long as the table is thick, and 0.85 radius more on each side of a flanged opening.
			n.add_node("hole", hole, false, true);
			n.add_node("reach", design.thickness + 1.7 * hole);
			n.add_sum("reach", {{"reach", 1.0}, {"thickness", -1.0}, {"hole", -1.7}}, 0.0, GRM_EXACT_SIGMA_DEX);
			relation("plugArea", 0.005, {{"hole", 2.0}}, PI);
			relation("plugMass", 1e-4, {{"plugArea", 1.0}, {"reach", 1.0}}, AIR_DENSITY);
		}
		const auto result = settled(n, "Unresolved table");

		TablePlate plate;
		plate.across = result["halfAcross"];
		plate.along = result["halfAlong"];
		plate.surfaceMass = result["surfaceMass"];
		plate.bendAcross = result["bendAcross"];
		plate.bendAlong = result["bendAlong"];
		plate.bendBoth = result["bendBoth"];
		plate.twist = result["twist"];
		plate.stretchAcross = result["stretchAcross"];
		plate.stretchAlong = result["stretchAlong"];
		plate.stretchBoth = result["stretchBoth"];
		plate.shear = result["sheared"];
		plate.airSpring = result["airSpring"];
		if (arched)
		{
			plate.curveAcross = result["curveAcross"];
			plate.curveAlong = shape.rolled ? 0.0 : result["curveAlong"];
		}
		if (hole > 0.0)
		{
			plate.plugArea = result["plugArea"];
			plate.plugMass = result["plugMass"];
		}
		plate.wall = wood.skin() ? 0.0 : shape.wall;
		plate.tension = wood.skin() ? design.tension : 0.0;
		return plate;
	}

	// A beam of the bridge's section over its two feet, reduced to what the string feels: as stiff as the beam under it, and
	// ringing on hard ground as the beam does. What does not ring with the string stays with the feet.
	BridgeMotion BodySolver::bridge(const BodyDesign &design)
	{
		const auto &shape = body::bridgeOf(design.kind, design.carrier);
		if (!(design.bridge > 0.0))
			throw std::domain_error("a bridge without a thickness");
		const double whole = shape.density * shape.width * shape.foot * design.bridge + shape.legs, exact = GRM_EXACT_SIGMA_DEX;
		grm::Network n;
		const auto relation = relationsOf(n);
		n.add_node("thickness", design.bridge, false, true);
		relation("plate", whole, {{"thickness", 1.0}}, shape.density * shape.width * shape.foot);
		n.add_node("mass", whole);
		n.add_sum("mass", {{"mass", 1.0 / whole}, {"plate", -1.0 / whole}}, shape.legs / whole, exact);
		BridgeMotion out;
		if (!shape.hollow)
		{
			out.mass = settled(n, "Unresolved bridge")["mass"];
			return out;
		}
		const double span = shape.feet, reach = 1.0 - shape.lean * shape.lean;
		relation("rigidity", 10.0, {{"thickness", 3.0}}, shape.young * shape.foot / 12.0);
		relation("spring", 1e6, {{"rigidity", 1.0}}, 48.0 / (span * span * span * reach * reach));
		relation("grounded", 1e8, {{"rigidity", 1.0}, {"plate", -1.0}}, std::pow(PI / span, 4.0) * shape.width);
		relation("head", 0.5 * whole, {{"spring", 1.0}, {"grounded", -1.0}}, 1.0);
		n.add_node("base", 0.5 * whole);
		n.add_sum("base", {{"base", 1.0 / whole}, {"head", 1.0 / whole}, {"mass", -1.0 / whole}}, 0.0, exact);
		relation("floating", 1e8, {{"grounded", 1.0}, {"mass", 1.0}, {"base", -1.0}}, 1.0);
		relation("feet", 5.0, {{"head", 0.5}, {"base", -0.5}, {"mass", -0.5}}, 1.0);
		relation("top", 5.0, {{"base", 0.5}, {"head", -0.5}, {"mass", -0.5}}, 1.0);
		const auto result = settled(n, "Unresolved bridge");
		out.mass = result["mass"];
		out.squared = result["floating"];
		out.feet = -result["feet"]; // against the strings
		out.top = result["top"];
		return out;
	}

	// The last bodies built, shared by the solver and by the drawings.
	class BodySolver::Workshop
	{
	public:
		bool find(const BodyDesign &design, Built &found) const
		{
			const std::lock_guard<std::mutex> lock(guard);
			const auto it = std::find_if(kept.begin(), kept.end(), [&design](const auto &b) { return b.first.sameBody(design); });
			if (it != kept.end())
				found = it->second;
			return it != kept.end();
		}
		void keep(const BodyDesign &design, const Built &made)
		{
			constexpr std::size_t KEPT = 24;
			const std::lock_guard<std::mutex> lock(guard);
			kept.emplace_front(design, made);
			if (kept.size() > KEPT)
				kept.pop_back();
		}

	private:
		mutable std::mutex guard;
		std::deque<std::pair<BodyDesign, Built>> kept;
	};

	BodySolver::Workshop &BodySolver::workshop()
	{
		static Workshop shared;
		return shared;
	}

	Soundboard BodySolver::solve(const BodyDesign &design)
	{
		Built made;
		if (workshop().find(design, made))
			return made.board;
		made = build(design);
		workshop().keep(design, made);
		return made.board;
	}

	std::shared_ptr<const TableFigure> BodySolver::figure(const BodyDesign &design)
	{
		Built made;
		return workshop().find(design, made) ? made.figure : nullptr;
	}

	BodySolver::Built BodySolver::build(const BodyDesign &design)
	{
		const auto &shape = shapeOf(design);
		const double loss = TableWoods::get(design.wood).loss;
		const auto carried = bridge(design);
		const auto sized = plate(design);
		const TableModes table(sized);
		const auto bare = bareTable(design, sized, table);
		std::vector<TableMode> heard; // the others never move under the bridge
		std::copy_if(bare.begin(), bare.end(), std::back_inserter(heard), [](const TableMode &m) { return std::abs(m.port) > body::DEAF_PORT; });

		// The bridge stands on the table: both swing together where a push between them would not part them. How far it does
		// climbs from one mode of either of them to the next one, so each pair holds one mode of the body.
		struct Part
		{
			double squared, port;
			const TableMode *table; // none for the bending of the bridge
		};
		std::vector<Part> parts;
		for (const auto &m : heard)
			parts.push_back({m.squared, m.port, &m});
		if (carried.squared > 0.0)
			parts.push_back({carried.squared, carried.feet, nullptr});
		std::sort(parts.begin(), parts.end(), [](const Part &a, const Part &b) { return a.squared < b.squared; });
		const auto parted = [&](double squared)
		{
			double sum = -1.0 / (carried.mass * squared);
			for (const auto &m : parts)
				sum += m.port * m.port / (m.squared - squared);
			return sum;
		};
		Soundboard out;
		// The modes of the body are mixes of those of the bare table: the ones just above still count.
		constexpr int DRAWN = 2 * TableFigure::MODES, POINTS = TableFigure::SIDE * TableFigure::SIDE;
		const auto drawings = table.draw(DRAWN, TableFigure::SIDE);
		auto figure = std::make_shared<TableFigure>();
		constexpr int BISECTIONS = 48;
		for (std::size_t j = 0; j < parts.size() && out.count < board::CAPACITY; ++j)
		{
			double low = j > 0 ? parts[j - 1].squared : 0.0, high = parts[j].squared;
			for (int step = 0; step < BISECTIONS; ++step)
			{
				const double middle = 0.5 * (low + high);
				(parted(middle) > 0.0 ? high : low) = middle;
			}
			const double squared = low;
			if (!(squared > 0.0))
				continue;
			// Pushed apart by 1 N at that rate, then scaled to a modal mass of 1 kg, table and bridge together.
			const double rigid = 1.0 / (carried.mass * squared);
			double mass = carried.mass * rigid * rigid, wood = 0.0, bone = 0.0, port = rigid, flow = 0.0, towards = 0.0;
			for (const auto &m : parts)
			{
				const double q = (m.table ? m.port : -m.port) / (m.squared - squared), bent = m.squared * q * q;
				mass += q * q;
				if (m.table)
				{
					wood += bent;
					flow += m.table->flow * q;
					towards += m.table->heard * q;
				}
				else
				{
					bone += bent;
					port += carried.top * q;
				}
			}
			const double norm = 1.0 / std::sqrt(mass);
			port *= norm;
			flow *= norm;
			towards *= norm;
			const double elastic = (wood + bone) * norm * norm, rubbed = (loss * wood + body::bridgeOf(design.kind, design.carrier).loss * bone) / (wood + bone);
			// What the mode bends and what it blows settle how fast it swings, how fast it dies and how far it is heard. A body
			// small against its wavelength sends air all round, a large one only in front of it.
			const double hz = std::sqrt(squared) / (2.0 * PI);
			const double span = std::sqrt(squared) / SPEED_OF_SOUND * 0.5 * design.width, front = 0.5 + 0.5 * span * span / (1.0 + span * span);
			grm::Network n;
			n.add_node("hz", hz);
			n.add_node("wood", hz);
			n.add_node("air", 1.0);
			n.add_node("loss", hz);
			n.add_log("Rayleigh", {{"hz", 2.0}}, std::log10(elastic / (4.0 * PI * PI)), GRM_EXACT_SIGMA_DEX);
			n.add_log("wood", {{"wood", 1.0}, {"hz", -1.0}}, std::log10(PI * rubbed), GRM_EXACT_SIGMA_DEX);
			const double blown = std::max(flow * flow, 1e-9);
			n.add_log("air", {{"air", 1.0}, {"hz", -2.0}}, std::log10(front * AIR_DENSITY * PI * blown / SPEED_OF_SOUND), GRM_EXACT_SIGMA_DEX);
			n.add_sum("loss", {{"loss", 1.0 / hz}, {"wood", -1.0 / hz}, {"air", -1.0 / hz}}, 0.0, GRM_EXACT_SIGMA_DEX);
			const auto mode = settled(n, "Unresolved mode of a body");
			const int k = out.count++;
			out.frequency[k] = mode["hz"];
			out.loss[k] = mode["loss"];
			out.port[k] = port;
			out.pressure[k] = front * AIR_DENSITY * towards / (2.0 * PI * body::LISTENING_DISTANCE);
			if (k >= TableFigure::MODES)
				continue;
			figure->modes.emplace_back();
			auto &drawn = figure->modes.back();
			drawn.hz = static_cast<float>(out.frequency[k]);
			drawn.width = static_cast<float>(out.loss[k] / PI);
			drawn.port = static_cast<float>(port);
			for (const auto &m : parts)
				if (m.table != nullptr && m.table->rank < std::min(DRAWN, table.count()))
				{
					const auto share = static_cast<float>(norm * m.port / (m.squared - squared));
					const float *bareShape = drawings.data() + m.table->rank * POINTS;
					for (std::size_t p = 0; p < POINTS; ++p)
						drawn.shape[p] += share * bareShape[p];
				}
		}
		out.plateCount = out.count;
		out.response = figure->response = responseOf(out);
		return {out, figure};
	}
}
