// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/PresetManager.h"
#include "core/ParameterRegistry.h"
#include "core/PresetState.h"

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
			if (def.session)
				continue;
			if (auto *param = apvts.getParameter(def.id))
				param->setValueNotifyingHost(param->convertTo0to1(def.defaultValue));
		}
	}

	bool PresetManager::saveUser(const juce::String &name)
	{
		const auto parameters = apvts.copyState().createXml();
		if (parameters == nullptr || !library.write(name, *PresetState::sound(*parameters)))
			return false;
		select(name);
		if (onPresetSaved)
			onPresetSaved(currentName());
		return true;
	}

	bool PresetManager::loadUser(const juce::String &name)
	{
		const auto xml = library.read(name);
		if (xml == nullptr || !xml->hasTagName(apvts.state.getType()))
			return false;
		if (const auto now = apvts.copyState().createXml())
			PresetState::keepSession(*xml, *now);
		apvts.replaceState(juce::ValueTree::fromXml(*xml));
		current = 1 + library.names().indexOf(PresetLibrary::legalName(name));
		return true;
	}

	juce::String PresetManager::currentName() const
	{
		return current >= 0 ? programName(current) : juce::String();
	}

	bool PresetManager::saveCurrent()
	{
		return isUserPreset() && saveUser(currentName());
	}

	bool PresetManager::renameCurrent(const juce::String &name)
	{
		const auto oldName = currentName();
		if (!isUserPreset() || !library.rename(oldName, name))
			return false;
		select(name);
		if (onPresetRenamed)
			onPresetRenamed(oldName, currentName());
		return true;
	}

	bool PresetManager::removeCurrent()
	{
		if (!isUserPreset() || !library.remove(currentName()))
			return false;
		current = NO_PRESET; // the sound stays as it is, saved under no name
		if (onProgramsChanged)
			onProgramsChanged();
		return true;
	}

	void PresetManager::showLoaded(const juce::String &name)
	{
		const int index = library.names().indexOf(PresetLibrary::legalName(name));
		const int shown = name == INIT_NAME ? 0 : index >= 0 ? 1 + index : NO_PRESET;
		if (shown == current)
			return;
		current = shown;
		if (onProgramsChanged)
			onProgramsChanged();
	}

	void PresetManager::select(const juce::String &name)
	{
		current = 1 + library.names().indexOf(PresetLibrary::legalName(name));
		if (onProgramsChanged)
			onProgramsChanged();
	}
}
