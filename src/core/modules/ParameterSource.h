// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cstddef>

namespace instrument
{
	// Read access to the current raw value of every parameter, indexed like ParameterRegistry::definitions().
	// Implementations must be safe to read from the solver thread.
	class ParameterSource
	{
	public:
		virtual ~ParameterSource() = default;
		virtual float valueAt(std::size_t index) const = 0;
	};
}
