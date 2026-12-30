// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/stage/IconFiles.h"
#include <juce_core/juce_core.h>

namespace grmtest
{
	bool IconFiles::isDrawable(const std::string &file)
	{
		const auto svg = juce::XmlDocument::parse(juce::File(GRM_ICONS_DIR).getChildFile(file));
		if (svg == nullptr || !svg->hasTagName("svg") || svg->getStringAttribute("viewBox") != "0 0 256 256")
			return false;
		const auto *path = svg->getChildByName("path");
		return path != nullptr && path->getStringAttribute("d").isNotEmpty();
	}
}
