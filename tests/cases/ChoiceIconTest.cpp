// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/ChoiceIconTest.h"
#include <juce_core/juce_core.h>
#include <cstdio>
#include <set>
#include <string>
#include "core/ParameterRegistry.h"
#include "models/ChoiceIconSet.hpp"

namespace grmtest
{
	namespace
	{
		bool isDrawableSvg(const juce::File &file)
		{
			const auto svg = juce::XmlDocument::parse(file);
			if (svg == nullptr || !svg->hasTagName("svg") || svg->getStringAttribute("viewBox") != "0 0 256 256")
				return false;
			const auto *path = svg->getChildByName("path");
			return path != nullptr && path->getStringAttribute("d").isNotEmpty();
		}
	}

	bool ChoiceIconTest::run()
	{
		bool ok = true;
		const juce::File iconDir(GRM_ICONS_DIR);
		std::set<std::string> covered;

		for (const auto &def : instrument::ParameterRegistry::definitions())
		{
			if (def.type != instrument::ParamType::Choice)
				continue;
			const auto *set = ui::findChoiceIconSet(def.id);
			if (set == nullptr)
			{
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
			for (const auto *file : set.files)
			{
				if (!isDrawableSvg(iconDir.getChildFile(file)))
				{
					std::printf("    %s: missing or not a drawable 256-unit SVG\n", file);
					ok = false;
				}
			}
		}

		std::printf("    %zu choice parameters with icons, %zu icon sets checked\n", covered.size(), ui::choiceIconSets().size());
		return ok;
	}
}
