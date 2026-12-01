// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "models/RenderScenario.hpp"
#include "support/GoldenStore.h"
#include "support/OfflineRenderer.h"

namespace grmtest
{
	// Non-regression test: renders every scenario and compares it to the recorded reference,
	// or records the references when running in Record mode.
	class GoldenRenderTest
	{
	public:
		enum class Mode
		{
			Record,
			Compare
		};

		GoldenRenderTest(GoldenStore store, Mode mode);

		bool run(const std::vector<RenderScenario> &scenarios) const;

	private:
		bool compare(const RenderScenario &scenario, const std::vector<float> &rendered) const;

		GoldenStore store;
		Mode mode;
		OfflineRenderer renderer;
	};
}
