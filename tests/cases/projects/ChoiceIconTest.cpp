// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/projects/ChoiceIconTest.h"
#include <cstdio>
#include <set>
#include <string>
#include "core/modules/ParameterRegistry.h"
#include "models/window/ChoiceIconSet.hpp"
#include "support/stage/IconFiles.h"

namespace grmtest
{
	bool ChoiceIconTest::run()
	{
		bool ok = true;
		std::set<std::string> covered;

		for (const auto &def : instrument::ParameterRegistry::definitions())
		{
			if (def.type != instrument::ParamType::Choice)
				continue;
			if (def.menu)
			{
				const std::set<std::string> labels(def.choices.begin(), def.choices.end());
				ok &= !labels.empty() && labels.count("") == 0 && labels.size() == def.choices.size();
			}
			const auto *set = ui::findChoiceIconSet(def.id);
			if (def.menu && set == nullptr)
				continue;
			if (set == nullptr)
			{
				// The tempo-synced rate is a discrete rotary control, not an icon selector.
				constexpr char nonIconSuffix[] = "_lfo_sync_division";
				const auto suffixLength = sizeof(nonIconSuffix) - 1;
				if (def.id.size() >= suffixLength && def.id.compare(def.id.size() - suffixLength, suffixLength, nonIconSuffix) == 0)
					continue;
				std::printf("    %s: no icon set\n", def.id.c_str());
				ok = false;
				continue;
			}
			covered.insert(set->suffix);
			if (set->files.size() != def.choices.size())
			{
				std::printf("    %s: %zu icons for %zu choices\n", def.id.c_str(), set->files.size(), def.choices.size());
				ok = false;
			}
		}

		for (const auto &set : ui::choiceIconSets())
		{
			if (covered.count(set.suffix) == 0)
			{
				std::printf("    icon set '%s' matches no choice parameter\n", set.suffix);
				ok = false;
			}
			for (size_t i = 0; i < set.files.size(); ++i)
			{
				const auto *file = set.files[i];
				if (std::string(set.suffix) == "lfo_target" && i >= instrument::LfoRateBase && *file == 0)
					continue;
				if (!IconFiles::isDrawable(file))
				{
					std::printf("    %s: missing or not a drawable 256-unit SVG\n", file);
					ok = false;
				}
			}
		}

		std::printf("    %zu icon-backed choice parameters, %zu icon sets checked\n", covered.size(), ui::choiceIconSets().size());
		return ok;
	}
}
