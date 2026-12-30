// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "models/RenderScenario.hpp"

namespace grmtest
{
	// Renders a scenario offline through the solver and the audio engine, without any plugin host.
	// Output is interleaved stereo float samples.
	class OfflineRenderer
	{
	public:
		// `load`, when given, receives the engine's processing time in each second, as a fraction of real time.
		std::vector<float> render(const RenderScenario &scenario, std::vector<double> *load = nullptr) const;
	};
}
