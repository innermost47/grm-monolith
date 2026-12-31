// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// Whether the loops written for four doubles in one register may run on this processor.
	class WideProcessor
	{
	public:
		static bool here();
	};
}
