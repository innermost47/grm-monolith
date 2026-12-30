// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/stage/FakeParameterSource.h"
#include <stdexcept>
#include "core/modules/ParameterRegistry.h"

namespace grmtest
{
	FakeParameterSource::FakeParameterSource()
	{
		const auto &defs = instrument::ParameterRegistry::definitions();
		count = defs.size();
		values = std::make_unique<std::atomic<float>[]>(count);
		for (std::size_t i = 0; i < count; ++i)
			values[i].store(defs[i].defaultValue);
	}

	float FakeParameterSource::valueAt(std::size_t index) const
	{
		return values[index].load();
	}

	void FakeParameterSource::set(const std::string &id, float value)
	{
		const auto &defs = instrument::ParameterRegistry::definitions();
		for (std::size_t i = 0; i < count; ++i)
		{
			if (defs[i].id == id)
			{
				values[i].store(value);
				return;
			}
		}
		throw std::invalid_argument("unknown parameter " + id);
	}
}
