// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include <vector>
#include "core/modules/ParameterSource.h"
#include "models/modules/ParamDef.hpp"
#include "models/room/RoomSurface.hpp"
#include "models/modules/Settings.hpp"

namespace instrument
{
	// Single source of truth for every automatable parameter (ids, ranges, defaults, choice lists).
	class ParameterRegistry
	{
	public:
		static const std::vector<ParamDef> &definitions();

		// "m1_" .. "m4_" for module index 0..3.
		static std::string padId(int pad, const char *what); // "pad3_place", without the module
		static std::string modulePrefix(int moduleIndex);

		// Id suffix of the module parameter an LFO target modulates ("" for none, "pan" for pan...).
		static std::string lfoPrefix(const std::string &module, int slot);
		static std::string lfoTargetSuffix(int target);

		// Id suffixes of a module's snare unit settings, strainer first.
		static const std::vector<std::string> &snareUnitSuffixes();

		// Id of the sympathy parameter between two modules (order free), e.g. "coup_1_3".
		static std::string couplingId(int moduleA, int moduleB);

		// Id of the material choice of a room surface ("coup_walls", "coup_floor", "coup_ceiling").
		static std::string roomSurfaceId(RoomSurface surface);

		// Settings filled with every parameter's default value.
		// Whether a parameter belongs to the session rather than to the sound (ParamDef::session).
		static bool isSession(const std::string &id);

		static Settings defaults();

		// Settings filled with the current value of every parameter of `source`.
		static Settings snapshot(const ParameterSource &source);

		// Copies every declared parameter into `out`, clamped to its declared range (missing ones take
		// their default). Returns false if any value is NaN or infinite.
		static bool sanitize(const Settings &in, Settings &out);
	};
}
