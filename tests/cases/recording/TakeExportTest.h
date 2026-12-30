// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The last touch on a take and its file: how loud it is measured against the signals of the standards, that it reaches its loudness
	// and never goes over its ceiling, that nothing clicks when a knob turns, and that every file says exactly what was heard.
	class TakeExportTest final : public TestCase
	{
	public:
		const char *name() const override { return "TakeExport"; }
		bool run() override;
	};
}
