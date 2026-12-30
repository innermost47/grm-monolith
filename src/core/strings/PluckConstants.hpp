// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/bodies/MaterialId.hpp"

namespace instrument::pluck
{
	enum Tool { Classic, Pad, Nail, Mizrab, Nylon, Glass, Brass, Film, Coconut, Count };
	constexpr const char *TOOL = "pluck_tool", *SPAN = "pluck_span", *WIDTH = "pluck_width";
	constexpr const char *NAMES[Count]{"Classic", "Finger pad", "Fingernail", "Steel mizrab", "Nylon pick",
		"Glass blade", "Brass blade", "Mylar ribbon", "Coconut java"};
	constexpr const char *KEYS[Count]{"classic", "pad", "nail", "mizrab", "nylon", "glass", "brass", "film", "coconut"};
	constexpr int MATERIALS[Count - Mizrab]{MATERIAL_STEEL, MATERIAL_NYLON, MATERIAL_GLASS, MATERIAL_BRASS, MATERIAL_MYLAR, MATERIAL_COCONUT};
	// Steel gauge and nylon thickness from the references in docs/PLUCK.md.
	// The java of the sarod is a triangle of polished coconut shell, about 2.5 mm thick (docs/PLUCK.md).
	// Other blades are virtual builds. Dimensions in millimetres.
	constexpr double THICKNESS[Count - Mizrab]{0.82, 0.73, 0.73, 0.73, 0.125, 2.5};
	// What touches the string: the whole gauge, or the edge a thick plectrum is cut down to (estimate).
	constexpr double EDGE[Count - Mizrab]{0.82, 0.73, 0.73, 0.73, 0.125, 1.0};
	constexpr int SPANS[]{5, 10, 20};
	constexpr int WIDTHS[]{1, 5, 10, 20};
	constexpr int DEFAULT_SPAN = 1;
	constexpr double BLADE_WIDTH = 10.0;
	constexpr double FINGER_MASS = 0.0005, NAIL_STIFFNESS = 3000.0;
	constexpr double TIP_MASS_RATIO = 33.0 / 140.0;
}
