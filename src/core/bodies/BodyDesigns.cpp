// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/bodies/BodyDesigns.h"
#include <cmath>
#include "core/bodies/BodyConstants.hpp"

namespace instrument
{
	namespace
	{
		constexpr double CM = 1e-2, MM = 1e-3;

		struct Size
		{
			const char *id;
			double BodyDesign::*size;
			double unit; // of the knob, in SI
		};
		constexpr Size SIZES[] = {{body::WIDTH_ID, &BodyDesign::width, CM}, {body::THICKNESS_ID, &BodyDesign::thickness, MM}, {body::ARCH_ID, &BodyDesign::arch, MM},
								  {body::TENSION_ID, &BodyDesign::tension, 1.0}, {body::DEPTH_ID, &BodyDesign::depth, CM}, {body::HOLE_ID, &BodyDesign::hole, CM},
								  {body::SEAT_ID, &BodyDesign::seat, 1.0}, {body::BRIDGE_ID, &BodyDesign::bridge, MM}};
	}

	BodyDesign BodyDesigns::read(const Knobs &value)
	{
		BodyDesign design;
		design.kind = static_cast<int>(std::lround(value(body::KIND_ID)));
		design.wood = static_cast<int>(std::lround(value(body::WOOD_ID)));
		for (const auto &s : SIZES)
			design.*s.size = value(s.id) * s.unit;
		design.listen = value(body::LISTEN_ID);
		design.carrier = static_cast<int>(std::lround(value(body::CARRIER_ID)));
		return design;
	}

	BodyDesign BodyDesigns::usual(int kind)
	{
		const auto &shape = body::SHAPES[body::known(kind) ? kind : BodyNone];
		BodyDesign design;
		design.kind = kind;
		design.wood = shape.wood;
		design.width = shape.width;
		design.thickness = shape.thickness;
		design.arch = shape.arch;
		design.tension = shape.tension;
		design.depth = shape.depth;
		design.hole = shape.hole;
		design.bridge = body::bridgeOf(kind, BridgeAsBuilt).thickness;
		return design;
	}

	std::vector<std::pair<std::string, double>> BodyDesigns::knobsOf(const BodyDesign &design)
	{
		std::vector<std::pair<std::string, double>> knobs{{body::KIND_ID, design.kind}, {body::WOOD_ID, design.wood}, {body::CARRIER_ID, design.carrier}};
		for (const auto &s : SIZES)
			knobs.emplace_back(s.id, design.*s.size / s.unit);
		return knobs;
	}
}
