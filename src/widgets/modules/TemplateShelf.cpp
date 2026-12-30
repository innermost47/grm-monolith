// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/modules/TemplateShelf.h"
#include "core/projects/FactoryShelves.hpp"

using instrument::PresetManager;

std::vector<instrument::SoundEntry> TemplateShelf::entries() const
{
	const auto mine = presets.userPresetNames();
	std::vector<instrument::SoundEntry> all{{PresetManager::INIT_NAME, instrument::factoryShelves::START, false, 0}};
	for (const auto &one : PresetManager::shelves())
		all.push_back({PresetManager::titleOf(one.name), one.category, false, 1 + mine.size() + one.index});
	for (int i = 0; i < mine.size(); ++i)
		all.push_back({mine[i], presets.userCategory(mine[i]), true, 1 + i});
	return all;
}

bool TemplateShelf::take(const instrument::SoundEntry &entry)
{
	if (entry.mine && !presets.hasUserPreset(entry.name))
		return false;
	edits.choosePreset(entry.index);
	return selection()(entry);
}
