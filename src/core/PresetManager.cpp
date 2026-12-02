// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/PresetManager.h"
#include "core/FactoryPresetLibrary.h"
#include "core/ParameterRegistry.h"

namespace instrument
{
	PresetManager::PresetManager(juce::AudioProcessorValueTreeState &state) : apvts(state) {}

	int PresetManager::factoryCount() const
	{
		return static_cast<int>(FactoryPresetLibrary::presets().size());
	}

	juce::String PresetManager::factoryName(int index) const
	{
		return FactoryPresetLibrary::presets()[static_cast<size_t>(juce::jlimit(0, factoryCount() - 1, index))].name;
	}

	juce::String PresetManager::factoryCategory(int index) const
	{
		return FactoryPresetLibrary::presets()[static_cast<size_t>(juce::jlimit(0, factoryCount() - 1, index))].category;
	}

	void PresetManager::applyFactory(int index)
	{
		current = juce::jlimit(0, factoryCount() - 1, index);
		const auto settings = FactoryPresetLibrary::settingsOf(FactoryPresetLibrary::presets()[static_cast<size_t>(current)]);
		for (const auto &def : ParameterRegistry::definitions())
		{
			if (auto *param = apvts.getParameter(def.id))
				param->setValueNotifyingHost(param->convertTo0to1(settings.get(def.id, def.defaultValue)));
		}
	}

	juce::File PresetManager::userDirectory()
	{
		return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("GRM Monolith").getChildFile("Presets");
	}

	juce::StringArray PresetManager::userPresetNames() const
	{
		juce::StringArray names;
		for (const auto &file : userDirectory().findChildFiles(juce::File::findFiles, false, juce::String("*") + FILE_EXTENSION))
			names.add(file.getFileNameWithoutExtension());
		names.sort(true);
		return names;
	}

	bool PresetManager::saveUser(const juce::String &name)
	{
		const auto clean = juce::File::createLegalFileName(name.trim());
		if (clean.isEmpty() || !userDirectory().createDirectory())
			return false;
		const auto xml = apvts.copyState().createXml();
		return xml != nullptr && xml->writeTo(userDirectory().getChildFile(clean + FILE_EXTENSION));
	}

	bool PresetManager::loadUser(const juce::String &name)
	{
		const auto xml = juce::XmlDocument::parse(userDirectory().getChildFile(name + FILE_EXTENSION));
		if (xml == nullptr || !xml->hasTagName(apvts.state.getType()))
			return false;
		apvts.replaceState(juce::ValueTree::fromXml(*xml));
		return true;
	}
}
