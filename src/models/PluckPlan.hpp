// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	struct PluckPlan
	{
		double release = 0.0; // s, zero preserves the historical pulse
		double width = 0.0; // effective force footprint in metres
		double stiffness = 0.0; // N/m
		double mass = 0.0; // effective kg at the tip
	};
}
