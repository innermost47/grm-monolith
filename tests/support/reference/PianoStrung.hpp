// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <string>
#include <utility>
#include <vector>
#include "core/bodies/BodyConstants.hpp"
#include "core/bodies/BodyDesigns.h"
#include "core/engine/CoreConstants.hpp"
#include "core/strings/StringSetConstants.hpp"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/ModuleGeom.hpp"

// The knobs of a module that has the strings of a piano, alone and without a room, on the body one wants.
namespace grmtest::strung
{
	using namespace instrument;
	using Knobs = std::vector<std::pair<std::string, float>>;

	inline Knobs with(Knobs base, const Knobs &more)
	{
		for (const auto &one : more)
		{
			const auto it = std::find_if(base.begin(), base.end(), [&one](const auto &b) { return b.first == one.first; });
			if (it != base.end())
				it->second = one.second;
			else
				base.push_back(one);
		}
		return base;
	}
	inline Knobs piano(const Knobs &more = {})
	{
		return with({{"m1_geom", static_cast<float>(GEOM_STRING)}, {"m1_string_set", static_cast<float>(PianoStrings)}, {"m1_exciter", static_cast<float>(ExciterStrike)},
					 {"m1_shape", 1.0f}, {"m2_geom", 0.0f}, {ROOM_ON_ID, 0.0f}}, more);
	}
	inline Knobs onBody(int kind)
	{
		Knobs knobs;
		for (const auto &[knob, value] : BodyDesigns::knobsOf(BodyDesigns::usual(kind)))
			knobs.emplace_back("m1_" + knob, static_cast<float>(value));
		return knobs;
	}

	inline Knobs standing(int kind, const Knobs &more = {}) { return with(kind == BodyNone ? piano() : with(piano(), onBody(kind)), more); }
	inline const char *placeOf(int kind) { return kind == BodyNone ? "its table" : body::SHAPES[kind].name; }
}
