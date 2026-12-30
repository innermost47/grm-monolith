// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>

namespace grmtest
{
	// Renders one preset from the command line, to measure or to listen to:
	//   --render "Sitar" --out take.wav --seconds 6 --set "m1_loss=0.01,m1_pan=0"
	//   --events "0 on 36 0.7; 2 off 36; 2 set m1_lip_call 0.8; 3 preset Piano"
	// A .f32 output keeps the engine's own level (interleaved stereo floats).
	class RenderCommand
	{
	public:
		static bool run(const std::string &preset, const std::string &out, const std::string &seconds,
						const std::string &overrides, const std::string &events);
	};
}
