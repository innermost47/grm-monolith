// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include <algorithm>
#include <cmath>
#include <vector>
#include <utility>

namespace instrument
{
	enum class ParamType
	{
		Float,
		Choice,
		Bool
	};

	struct ParamDef
	{
		std::string id;
		std::string name;
		ParamType type = ParamType::Float;
		float min = 0.0f;
		float max = 1.0f;
		float defaultValue = 0.0f;
		std::string unit = "";
		std::vector<std::string> choices = {};
		bool logScale = false; // knob travel is logarithmic (for ranges spanning decades)
		// Belongs to the session (how the song is played), not to the sound: a preset neither saves nor changes it.
		bool session = false;
		bool retired = false; // does nothing any more: kept so that every other parameter keeps its place in hosts and sessions
		bool menu = false; // text menu in the advanced dialog, no icon strip

		// The knob's law: travel 0 to 1 against its value, the middle of a logarithmic knob being the geometric mean.
		float skew() const { return logScale ? std::log(0.5f) / std::log((std::sqrt(min * max) - min) / (max - min)) : 1.0f; }
		float valueAt(float travel) const
		{
			travel = std::clamp(travel, 0.0f, 1.0f);
			return min + (max - min) * (logScale && travel > 0.0f ? std::exp(std::log(travel) / skew()) : travel);
		}
		float travelOf(float value) const
		{
			const float share = std::clamp((value - min) / (max - min), 0.0f, 1.0f);
			return logScale ? std::pow(share, skew()) : share;
		}

		static ParamDef Float(std::string id, std::string name, float min, float max, float def, std::string unit = "")
		{
			return {id, name, ParamType::Float, min, max, def, unit, {}, false};
		}

		static ParamDef LogFloat(std::string id, std::string name, float min, float max, float def, std::string unit = "")
		{
			return {id, name, ParamType::Float, min, max, def, unit, {}, true};
		}

		static ParamDef Choice(std::string id, std::string name, std::vector<std::string> choices, int defaultIndex = 0)
		{
			return {id, name, ParamType::Choice, 0.0f, (float)(choices.empty() ? 0 : choices.size() - 1), (float)defaultIndex, "", choices, false};
		}

		static ParamDef Menu(std::string id, std::string name, std::vector<std::string> choices, int defaultIndex = 0)
		{
			auto def = Choice(std::move(id), std::move(name), std::move(choices), defaultIndex);
			def.menu = true;
			return def;
		}

		static ParamDef Bool(std::string id, std::string name, bool defaultVal = false)
		{
			return {id, name, ParamType::Bool, 0.0f, 1.0f, defaultVal ? 1.0f : 0.0f, "", {}, false};
		}
	};
}
