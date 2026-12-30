// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <string>
#include <utility>
#include <vector>
#include "core/engine/Engine.h"
#include "models/modules/Model.hpp"
#include "models/light/SoundLight.hpp"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	// One module alone, dry, and what the window would be told of it.
	class LightRig
	{
	public:
		using Knobs = std::vector<std::pair<std::string, float>>; // without the prefix of the module

		explicit LightRig(const Knobs &knobs = {});

		void play(double seconds, int block = RENDER_BLOCK_SIZE);
		void roll() { rolling = true; } // the transport of the host, from now on

		double whole() const;		// of all its pitches
		float at(double hz) const;	// around that pitch
		const instrument::ModuleLight &light() const { return seen.modules[0]; }

		std::unique_ptr<instrument::Engine> engine = std::make_unique<instrument::Engine>();
		std::unique_ptr<instrument::Model> model = std::make_unique<instrument::Model>();
		instrument::SoundLight seen;
		int pictures = 0;		   // received while it last played
		double power = 0.0;		   // mean square of the last moments rendered
		std::vector<double> sound; // all that was rendered last, on the left

	private:
		bool rolling = false;
		double quarters = 0.0;
	};
}
