// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/feel/FeelReading.h"
#include "core/feel/AttackField.h"
#include "core/modules/ParameterRegistry.h"

namespace instrument
{
	FeelRange FeelReading::range(int module) const
	{
		if (!place::isModule(module))
			return {};
		const juce::String prefix(ParameterRegistry::modulePrefix(module));
		const auto value = [&](const char *id) { return static_cast<double>(state.getRawParameterValue(prefix + id)->load()); };
		return FeelRange::of(value(feel::LEAST_ID), value(feel::MIDDLE_ID), value(feel::MOST_ID));
	}

	bool FeelReading::follows(int module) const { return place::isModule(module) && data.feel.hears(module); }

	std::optional<FeelHistory::Moment> FeelReading::latest() const
	{
		const auto &past = data.feel.past();
		const auto last = past.end() - 1;
		if (!data.isHeard() || !past.holds(last))
			return {};
		return past.read(last);
	}

	std::optional<double> FeelReading::effort(int module) const
	{
		const auto now = latestOf(module);
		return now ? std::optional(effortOf(now->energy[static_cast<std::size_t>(module)], range(module))) : std::nullopt;
	}

	std::optional<double> FeelReading::stored(int module) const
	{
		const auto now = latestOf(module);
		return now ? std::optional(static_cast<double>(now->reserve[static_cast<std::size_t>(module)])) : std::nullopt;
	}
}
