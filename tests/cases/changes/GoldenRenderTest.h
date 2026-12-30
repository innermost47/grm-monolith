// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "TestCase.h"
#include "models/RenderScenario.hpp"
#include "support/render/GoldenStore.h"
#include "support/render/OfflineRenderer.h"

namespace grmtest
{
	// Non-regression test: renders every catalog scenario and compares it to the recorded reference,
	// or records the references when running in Record mode.
	class GoldenRenderTest final : public TestCase
	{
	public:
		enum class Mode
		{
			Record,
			Compare
		};

		GoldenRenderTest(GoldenStore store, Mode mode);

		const char *name() const override { return "GoldenRender"; }
		bool run() override;

	private:
		bool compare(const RenderScenario &scenario, const std::vector<float> &rendered) const;

		GoldenStore store;
		Mode mode;
		OfflineRenderer renderer;
	};
}
