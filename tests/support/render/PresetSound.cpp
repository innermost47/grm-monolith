// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/render/PresetSound.h"
#include <algorithm>
#include <juce_core/juce_core.h>
#include "core/engine/CoreConstants.hpp"
#include "core/projects/PresetState.h"

namespace grmtest
{
	std::vector<std::string> PresetSound::names()
	{
		std::vector<std::string> all;
		for (const auto &file : juce::File(GRM_PRESETS_DIR).findChildFiles(juce::File::findFiles, false, "*.grmpreset"))
			all.push_back(file.getFileNameWithoutExtension().toStdString());
		std::sort(all.begin(), all.end());
		return all;
	}

	PresetSound::Values PresetSound::load(const std::string &nameOrPath)
	{
		const auto text = juce::String::fromUTF8(nameOrPath.c_str());
		const auto file = text.endsWithIgnoreCase(".grmpreset")
			? juce::File::getCurrentWorkingDirectory().getChildFile(text)
			: juce::File(GRM_PRESETS_DIR).getChildFile(text + ".grmpreset");
		const auto xml = juce::parseXML(file);
		Values values;
		if (xml == nullptr)
			return values;
		instrument::PresetState::upgrade(*xml);
		for (auto *param : xml->getChildWithTagNameIterator(instrument::APVTS_PARAM_TAG))
			values.emplace_back(param->getStringAttribute(instrument::APVTS_PARAM_ID).toStdString(),
				static_cast<float>(param->getDoubleAttribute(instrument::APVTS_PARAM_VALUE)));
		return values;
	}
}
