// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// Why a take ended without being asked to.
	enum class TakeEnd { None, DiskFull, DiskGone };
}
