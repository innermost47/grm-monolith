// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "InstrumentContract.hpp"
#include <vector>

namespace instrument
{
	inline const std::vector<grm::ParamDef> &get_model_parameters()
	{
		static const std::vector<grm::ParamDef> defs = []
		{
			std::vector<grm::ParamDef> p;

			const std::vector<std::string> geoms = {
				"Off", "String (1D)", "Bar (Beam)", "Membrane", "Disc (Cymbal/Bell)", "Plate (2D)", "Acoustic Tube"};

			for (int i = 1; i <= 4; ++i)
			{
				std::string prefix = "m" + std::to_string(i) + "_";
				int defGeom = (i == 1) ? 1 : ((i == 2) ? 5 : 0);

				p.push_back(grm::ParamDef::Choice(prefix + "geom", "Topology", geoms, defGeom));
				const std::vector<std::string> bodyTypes = {"Standard", "Dreadnought", "Archtop", "Jumbo", "Concert"};
				p.push_back(grm::ParamDef::Choice(prefix + "body", "Resonator Body", bodyTypes, 0));
				p.push_back(grm::ParamDef::Float(prefix + "body_size", "Body Size", 0.5f, 2.0f, 1.0f, "x"));
				p.push_back(grm::ParamDef::Float(prefix + "pitch", "Semitones", -24.0f, 24.0f, 0.0f, "st"));
				p.push_back(grm::ParamDef::Float(prefix + "shape_z", "Shape Z", 0.0f, 1.0f, 0.0f, ""));
				p.push_back(grm::ParamDef::Float(prefix + "shape_x", "Shape X", -1.0f, 1.0f, 0.0f, ""));
				p.push_back(grm::ParamDef::Float(prefix + "shape_y", "Shape Y", -1.0f, 1.0f, 0.0f, ""));
				p.push_back(grm::ParamDef::Float(prefix + "thickness", "Thickness", 0.0005f, 0.010f, 0.001f, "m"));
				p.push_back(grm::ParamDef::Float(prefix + "density", "Density", 500.0f, 15000.0f, 7850.0f, "kg/m³"));
				p.push_back(grm::ParamDef::Float(prefix + "young", "Young Mod.", 1e8f, 4e11f, 2e11f, "Pa"));
				p.push_back(grm::ParamDef::Float(prefix + "loss", "Loss (1/Q)", 1e-5f, 0.05f, 5e-4f, ""));
				p.push_back(grm::ParamDef::Float(prefix + "tension", "Tension", 5.0f, 5000.0f, 80.0f, "N"));
				p.push_back(grm::ParamDef::Float(prefix + "pos", "In Position", 0.01f, 0.99f, 0.15f, ""));
				p.push_back(grm::ParamDef::Float(prefix + "pickup", "Out Pickup", 0.01f, 0.99f, 0.80f, ""));
				p.push_back(grm::ParamDef::Float(prefix + "out_mix", "Out Send", 0.0f, 1.0f, (i == 1 || i == 2) ? 0.7f : 0.0f, ""));
				p.push_back(grm::ParamDef::Float(prefix + "pan", "Pan", -1.0f, 1.0f, (i == 1) ? -0.35f : ((i == 2) ? 0.35f : 0.0f), "L/R"));

				p.push_back(grm::ParamDef::Float(prefix + "strike_f", "Strike Force", 0.1f, 15.0f, 3.0f, "m/s"));
				p.push_back(grm::ParamDef::Float(prefix + "pluck_f", "Pluck Force", 0.1f, 50.0f, 5.0f, "N"));
				p.push_back(grm::ParamDef::Float(prefix + "bow_f", "Bow Force", 0.01f, 5.0f, 0.5f, "N"));
				p.push_back(grm::ParamDef::Float(prefix + "blow_f", "Blow Force", 0.01f, 5.0f, 0.5f, "N"));
				p.push_back(grm::ParamDef::Float(prefix + "break_f", "Break Force", 0.1f, 50.0f, 5.0f, "N"));

				p.push_back(grm::ParamDef::Choice(prefix + "lfo_wave", "LFO Wave", {"Sine", "Triangle", "Saw", "Square", "Chaos"}, 0));
				p.push_back(grm::ParamDef::Choice(
					prefix + "lfo_target",
					"LFO Target",
					{"None", "Tension", "Loss", "Shape Z", "Pickup", "Pitch", "Body Size", "Shape X", "Shape Y", "In Position", "Pan", "Strike Force"},
					0));
				p.push_back(grm::ParamDef::Float(prefix + "lfo_rate", "LFO Rate", 0.05f, 20.0f, 2.0f, "Hz"));
				p.push_back(grm::ParamDef::Float(prefix + "lfo_depth", "LFO Depth", 0.0f, 1.0f, 0.0f, ""));
			}

			p.push_back(grm::ParamDef::Float("coup_1_2", "Coupling 1 -> 2", 0.0f, 1.0f, 0.5f, ""));
			p.push_back(grm::ParamDef::Float("coup_2_3", "Coupling 2 -> 3", 0.0f, 1.0f, 0.0f, ""));
			p.push_back(grm::ParamDef::Float("coup_3_4", "Coupling 3 -> 4", 0.0f, 1.0f, 0.0f, ""));
			p.push_back(grm::ParamDef::Float("coup_1_3", "Direct 1 -> 3", 0.0f, 1.0f, 0.0f, ""));

			p.push_back(grm::ParamDef::Float("coup_room", "Room Size", 2.0f, 50.0f, 8.0f, "m"));
			p.push_back(grm::ParamDef::Float("coup_absorp", "Absorption", 0.01f, 1.0f, 0.25f, ""));
			p.push_back(grm::ParamDef::Float("coup_level", "Master Level", -30.0f, 12.0f, 0.0f, "dB"));

			return p;
		}();

		return defs;
	}
}