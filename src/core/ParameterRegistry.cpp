// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/ParameterRegistry.h"
#include <algorithm>
#include <cmath>
#include <string>
#include "core/CoreConstants.hpp"
#include "models/ModuleGeom.hpp"

namespace instrument
{
	namespace
	{
		constexpr float toFloat(double v) { return static_cast<float>(v); }

		// Shared ranges must convert to the exact float values the parameter layout always used.
		static_assert(toFloat(PARAM_LOSS_MIN) == 1e-5f && toFloat(PARAM_LOSS_MAX) == 0.05f, "loss range drift");
		static_assert(toFloat(PARAM_POSITION_MIN) == 0.01f && toFloat(PARAM_POSITION_MAX) == 0.99f, "position range drift");

		void addModuleParameters(std::vector<ParamDef> &p, int moduleNumber)
		{
			static const std::vector<std::string> geoms = {
				"Off", "String (1D)", "Bar (Beam)", "Membrane", "Disc (Cymbal/Bell)", "Plate (2D)", "Acoustic Tube"};
			static const std::vector<std::string> bodyTypes = {"Standard", "Dreadnought", "Archtop", "Jumbo", "Concert"};
			static const std::vector<std::string> lfoWaves = {"Sine", "Triangle", "Saw", "Square", "Chaos"};
			static const std::vector<std::string> lfoTargets = {
				"None", "Tension", "Loss", "Shape Z", "Pickup", "Pitch", "Body Size", "Shape X", "Shape Y", "In Position", "Pan", "Strike Force"};

			const int i = moduleNumber;
			const std::string prefix = "m" + std::to_string(i) + "_";
			const int defGeom = (i == 1) ? GEOM_STRING : ((i == 2) ? GEOM_PLATE : GEOM_OFF);

			p.push_back(ParamDef::Choice(prefix + "geom", "Topology", geoms, defGeom));
			p.push_back(ParamDef::Choice(prefix + "body", "Resonator Body", bodyTypes, 0));
			p.push_back(ParamDef::Float(prefix + "body_size", "Body Size", toFloat(PARAM_BODY_SIZE_MIN), toFloat(PARAM_BODY_SIZE_MAX), 1.0f, "x"));
			p.push_back(ParamDef::Float(prefix + "pitch", "Semitones", toFloat(PARAM_PITCH_MIN), toFloat(PARAM_PITCH_MAX), 0.0f, "st"));
			p.push_back(ParamDef::Float(prefix + "shape_z", "Shape Z", toFloat(PARAM_SHAPE_Z_MIN), toFloat(PARAM_SHAPE_Z_MAX), 0.0f, ""));
			p.push_back(ParamDef::Float(prefix + "shape_x", "Shape X", toFloat(PARAM_SHAPE_XY_MIN), toFloat(PARAM_SHAPE_XY_MAX), 0.0f, ""));
			p.push_back(ParamDef::Float(prefix + "shape_y", "Shape Y", toFloat(PARAM_SHAPE_XY_MIN), toFloat(PARAM_SHAPE_XY_MAX), 0.0f, ""));
			p.push_back(ParamDef::Float(prefix + "thickness", "Thickness", 0.0005f, 0.010f, 0.001f, "m"));
			p.push_back(ParamDef::Float(prefix + "density", "Density", 500.0f, 15000.0f, 7850.0f, "kg/m³"));
			p.push_back(ParamDef::Float(prefix + "young", "Young Mod.", 1e8f, 4e11f, 2e11f, "Pa"));
			p.push_back(ParamDef::Float(prefix + "loss", "Loss (1/Q)", toFloat(PARAM_LOSS_MIN), toFloat(PARAM_LOSS_MAX), 5e-4f, ""));
			p.push_back(ParamDef::Float(prefix + "tension", "Tension", toFloat(PARAM_TENSION_MIN), toFloat(PARAM_TENSION_MAX), 80.0f, "N"));
			p.push_back(ParamDef::Float(prefix + "pos", "In Position", toFloat(PARAM_POSITION_MIN), toFloat(PARAM_POSITION_MAX), 0.15f, ""));
			p.push_back(ParamDef::Float(prefix + "pickup", "Out Pickup", toFloat(PARAM_POSITION_MIN), toFloat(PARAM_POSITION_MAX), 0.80f, ""));
			p.push_back(ParamDef::Float(prefix + "out_mix", "Out Send", 0.0f, 1.0f, (i == 1 || i == 2) ? 0.7f : 0.0f, ""));
			p.push_back(ParamDef::Float(prefix + "pan", "Pan", toFloat(PARAM_PAN_MIN), toFloat(PARAM_PAN_MAX), (i == 1) ? -0.35f : ((i == 2) ? 0.35f : 0.0f), "L/R"));

			p.push_back(ParamDef::Float(prefix + "strike_f", "Strike Force", 0.1f, 15.0f, 3.0f, "m/s"));
			p.push_back(ParamDef::Float(prefix + "pluck_f", "Pluck Force", 0.1f, 50.0f, 5.0f, "N"));
			p.push_back(ParamDef::Float(prefix + "bow_f", "Bow Force", 0.01f, 5.0f, 0.5f, "N"));
			p.push_back(ParamDef::Float(prefix + "blow_f", "Blow Force", 0.01f, 5.0f, 0.5f, "N"));
			p.push_back(ParamDef::Float(prefix + "break_f", "Break Force", 0.1f, 50.0f, 5.0f, "N"));

			p.push_back(ParamDef::Choice(prefix + "lfo_wave", "LFO Wave", lfoWaves, 0));
			p.push_back(ParamDef::Choice(prefix + "lfo_target", "LFO Target", lfoTargets, 0));
			p.push_back(ParamDef::Float(prefix + "lfo_rate", "LFO Rate", 0.05f, 20.0f, 2.0f, "Hz"));
			p.push_back(ParamDef::Float(prefix + "lfo_depth", "LFO Depth", 0.0f, 1.0f, 0.0f, ""));
		}
	}

	const std::vector<ParamDef> &ParameterRegistry::definitions()
	{
		static const std::vector<ParamDef> defs = []
		{
			std::vector<ParamDef> p;

			for (int i = 1; i <= NUM_MODULES; ++i)
				addModuleParameters(p, i);

			p.push_back(ParamDef::Float("coup_1_2", "Coupling 1 -> 2", 0.0f, 1.0f, 0.5f, ""));
			p.push_back(ParamDef::Float("coup_2_3", "Coupling 2 -> 3", 0.0f, 1.0f, 0.0f, ""));
			p.push_back(ParamDef::Float("coup_3_4", "Coupling 3 -> 4", 0.0f, 1.0f, 0.0f, ""));
			p.push_back(ParamDef::Float("coup_1_3", "Direct 1 -> 3", 0.0f, 1.0f, 0.0f, ""));

			p.push_back(ParamDef::Float("coup_room", "Room Size", 2.0f, 50.0f, 8.0f, "m"));
			p.push_back(ParamDef::Float("coup_absorp", "Absorption", 0.01f, 1.0f, 0.25f, ""));
			p.push_back(ParamDef::Float("coup_level", "Master Level", -30.0f, 12.0f, 0.0f, "dB"));

			return p;
		}();

		return defs;
	}

	Settings ParameterRegistry::defaults()
	{
		Settings settings;
		for (const auto &def : definitions())
			settings.values[def.id] = def.defaultValue;
		return settings;
	}

	bool ParameterRegistry::sanitize(const Settings &in, Settings &out)
	{
		for (const auto &def : definitions())
		{
			const float value = in.get(def.id, def.defaultValue);
			if (!std::isfinite(value))
				return false;
			out.values[def.id] = std::clamp(value, def.min, def.max);
		}
		return true;
	}

	Settings ParameterRegistry::snapshot(const ParameterSource &source)
	{
		const auto &defs = definitions();
		Settings settings;
		for (std::size_t i = 0; i < defs.size(); ++i)
			settings.values[defs[i].id] = source.valueAt(i);
		return settings;
	}
}
