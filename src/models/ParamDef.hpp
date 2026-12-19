// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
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
		bool menu = false; // text menu in the advanced dialog, no icon strip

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
