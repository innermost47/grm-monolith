// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/strings/ModuleStrings.h"
#include "core/modules/ModulePower.hpp"
#include "core/modules/ParameterRegistry.h"
#include "core/strings/StringRules.hpp"

namespace instrument
{
	ModuleStrings::ModuleStrings(const juce::AudioProcessorValueTreeState &state, int module)
	{
		const juce::String prefix(ParameterRegistry::modulePrefix(module));
		const auto read = [&](const char *suffix) { return juce::roundToInt(state.getRawParameterValue(prefix + suffix)->load()); };
		strung = strings::present(power::soundingBody(static_cast<float>(read(power::ID)), read("geom")), read("keytrack") != 0);
		kind = static_cast<StringSet>(read("string_set"));
		itself = strings::isTanpura(strung, kind) && read(AUTO_TANPURA_ID) != 0;
	}
}
