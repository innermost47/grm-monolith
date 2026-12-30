// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/modules/ApvtsParameterSource.h"
#include "core/modules/ParameterRegistry.h"

namespace instrument
{
	ApvtsParameterSource::ApvtsParameterSource(juce::AudioProcessorValueTreeState &apvts)
	{
		const auto &defs = ParameterRegistry::definitions();
		rawValues.reserve(defs.size());
		for (const auto &def : defs)
		{
			auto *raw = apvts.getRawParameterValue(def.id);
			jassert(raw != nullptr);
			rawValues.push_back(raw);
		}
	}

	float ApvtsParameterSource::valueAt(std::size_t index) const
	{
		return rawValues[index]->load(std::memory_order_relaxed);
	}
}
