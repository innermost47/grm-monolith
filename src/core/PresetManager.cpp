// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/PresetManager.h"
#include "core/ParameterRegistry.h"

namespace instrument
{
	PresetManager::PresetManager(juce::AudioProcessorValueTreeState &state) : apvts(state) {}

	int PresetManager::programCount() const
	{
		return 1 + library.names().size();
	}

	juce::String PresetManager::programName(int index) const
	{
		const auto names = library.names();
		return juce::isPositiveAndBelow(index - 1, names.size()) ? names[index - 1] : juce::String(INIT_NAME);
	}

	void PresetManager::loadProgram(int index)
	{
		const auto names = library.names();
		if (juce::isPositiveAndBelow(index - 1, names.size()) && loadUser(names[index - 1]))
			return;
		applyDefaults();
		current = 0;
	}

	void PresetManager::applyDefaults()
	{
		for (const auto &def : ParameterRegistry::definitions())
		{
			if (auto *param = apvts.getParameter(def.id))
				param->setValueNotifyingHost(param->convertTo0to1(def.defaultValue));
		}
	}

	bool PresetManager::saveUser(const juce::String &name)
	{
		const auto xml = apvts.copyState().createXml();
		if (xml == nullptr || !library.write(name, *xml))
			return false;
		current = 1 + library.names().indexOf(juce::File::createLegalFileName(name.trim()));
		return true;
	}

	bool PresetManager::loadUser(const juce::String &name)
	{
		const auto xml = library.read(name);
		if (xml == nullptr || !xml->hasTagName(apvts.state.getType()))
			return false;
		apvts.replaceState(juce::ValueTree::fromXml(*xml));
		current = 1 + library.names().indexOf(name);
		return true;
	}
}
