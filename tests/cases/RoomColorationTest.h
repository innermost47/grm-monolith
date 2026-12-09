// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// A reverberator colours steady tones when its modes are too sparse: its delays must sum to at least
	// 0.15 T60 fs samples (Schroeder & Logan, 1961). Checks the network's order (lines plus decay all-passes) in
	// every room from dead to the most live, and that each all-pass fits the memory allocated for it.
	class RoomColorationTest final : public TestCase
	{
	public:
		const char *name() const override { return "RoomColoration"; }
		bool run() override;
	};
}
