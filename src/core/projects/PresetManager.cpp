// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/projects/PresetManager.h"
#include "core/projects/FactoryShelves.hpp"
#include "core/modules/ParameterRegistry.h"
#include "core/projects/PresetState.h"
#include "BinaryData.h"

namespace instrument
{
	namespace
	{
		const juce::StringPairArray &factoryResources()
		{
			static const auto resources = []
			{
				juce::StringPairArray result(false);
				for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
				{
					const auto *resource = BinaryData::namedResourceList[i];
					const juce::String file(BinaryData::getNamedResourceOriginalFilename(resource));
					if (file.endsWith(PresetLibrary::FILE_EXTENSION))
						result.set("Factory / " + file.upToLastOccurrenceOf(".", false, false), resource);
				}
				return result;
			}();
			return resources;
		}
	}

	const juce::StringArray &PresetManager::factoryNames()
	{
		return factoryResources().getAllKeys();
	}

	const std::vector<SoundEntry> &PresetManager::shelves()
	{
		static const auto all = []
		{
			std::vector<SoundEntry> places;
			for (const auto &place : factoryShelves::PLACES)
				for (int i = 0; i < factoryNames().size(); ++i)
					if (titleOf(factoryNames()[i]) == place.name)
						places.push_back({factoryNames()[i], place.category, false, i});
			return places;
		}();
		return all;
	}

	std::unique_ptr<juce::XmlElement> PresetManager::factorySound(const juce::String &name)
	{
		int size = 0;
		const auto *data = BinaryData::getNamedResource(factoryResources()[name].toRawUTF8(), size);
		auto xml = data != nullptr ? juce::parseXML(juce::String::fromUTF8(data, size)) : nullptr;
		if (xml != nullptr)
			PresetState::upgrade(*xml);
		return xml;
	}

	PresetManager::PresetManager(juce::AudioProcessorValueTreeState &state, InstrumentNames &instruments, KnobRests &knobRests, juce::File presetFolder)
		: apvts(state), names(instruments), rests(knobRests), library(std::move(presetFolder))
	{
		listen(true);
	}

	PresetManager::~PresetManager()
	{
		listen(false);
	}

	void PresetManager::listen(bool enable)
	{
		for (const auto &def : ParameterRegistry::definitions())
		{
			if (def.session)
				continue;
			if (enable)
				apvts.addParameterListener(def.id, this);
			else
				apvts.removeParameterListener(def.id, this);
		}
	}

	int PresetManager::programCount() const
	{
		return 1 + library.names().size() + factoryNames().size();
	}

	juce::String PresetManager::programName(int index) const
	{
		const auto own = library.names();
		if (juce::isPositiveAndBelow(index - 1, own.size()))
			return own[index - 1];
		const int slot = index - 1 - own.size();
		return juce::isPositiveAndBelow(slot, factoryNames().size()) ? factoryNames()[slot] : juce::String(INIT_NAME);
	}

	void PresetManager::loadProgram(int index)
	{
		const auto own = library.names();
		if (juce::isPositiveAndBelow(index - 1, own.size()) && loadUser(own[index - 1]))
			return;
		if (loadFactory(index - 1 - own.size(), index))
			return;
		applyDefaults();
		dirty.store(false);
		setSelection(0, INIT_NAME);
		if (onLoaded)
			onLoaded();
	}

	void PresetManager::applyDefaults()
	{
		names.set({});
		rolls = {};
		rests.set(KnobRests().all());
		for (const auto &def : ParameterRegistry::definitions())
		{
			if (def.session)
				continue;
			if (auto *param = apvts.getParameter(def.id))
				param->setValueNotifyingHost(param->convertTo0to1(def.defaultValue));
		}
	}

	bool PresetManager::saveUser(const juce::String &name, const juce::String &category)
	{
		const bool edited = dirty.exchange(false);
		const auto parameters = apvts.copyState().createXml();
		const auto sound = parameters != nullptr ? PresetState::sound(*parameters) : nullptr;
		if (sound != nullptr)
		{
			InstrumentNames::write(*sound, names.all());
			const auto written = rollsNow ? rollsNow() : SoundRolls::Rolls{};
			for (int m = 0; m < NUM_MODULES; ++m)
				if (const auto &kind = written[static_cast<std::size_t>(m)])
					SoundRolls::write(*sound, m, *kind);
		}
		if (sound == nullptr || !library.write(name, *sound, category))
		{
			if (edited)
				dirty.store(true);
			return false;
		}
		rests.set(KnobRests::of(*sound));
		select(name);
		if (onPresetSaved)
			onPresetSaved(currentName());
		return true;
	}

	bool PresetManager::loadUser(const juce::String &name)
	{
		if (!applySound(library.read(name)))
			return false;
		select(name, false);
		if (onLoaded)
			onLoaded();
		return true;
	}

	bool PresetManager::loadFactory(int slot, int program)
	{
		if (!juce::isPositiveAndBelow(slot, factoryNames().size()))
			return false;
		const auto &name = factoryNames()[slot];
		if (!applySound(factorySound(name)))
			return false;
		setSelection(program, name);
		if (onLoaded)
			onLoaded();
		return true;
	}

	bool PresetManager::applySound(std::unique_ptr<juce::XmlElement> xml)
	{
		if (xml == nullptr || !xml->hasTagName(apvts.state.getType()))
			return false;
		if (const auto now = apvts.copyState().createXml())
			PresetState::keepSession(*xml, *now);
		PresetState::upgrade(*xml);
		names.set(InstrumentNames::take(*xml));
		rolls = SoundRolls::take(*xml);
		rests.set(KnobRests::of(*xml));
		apvts.replaceState(juce::ValueTree::fromXml(*xml));
		dirty.store(false);
		return true;
	}

	KnobRests::Values PresetManager::restsOf(const juce::String &name) const
	{
		if (name == INIT_NAME)
			return KnobRests().all();
		auto sound = factoryNames().contains(name) ? factorySound(name) : library.read(name);
		if (sound == nullptr)
			return {};
		PresetState::upgrade(*sound);
		return KnobRests::of(*sound);
	}

	juce::String PresetManager::currentName() const
	{
		const juce::ScopedLock guard(nameLock);
		return selectedName;
	}

	void PresetManager::setSelection(int index, const juce::String &name)
	{
		const juce::ScopedLock guard(nameLock);
		current = index;
		factorySelected = factoryNames().contains(name);
		selectedName = name;
	}

	bool PresetManager::discardChanges()
	{
		if (current == 0)
		{
			loadProgram(0);
			return true;
		}
		if (factorySelected)
		{
			const int slot = factoryNames().indexOf(currentName());
			return loadFactory(slot, 1 + library.names().size() + slot);
		}
		return isUserPreset() && loadUser(currentName());
	}

	bool PresetManager::renameUser(const juce::String &from, const juce::String &to)
	{
		const auto oldName = PresetLibrary::legalName(from), newName = PresetLibrary::legalName(to);
		const bool loaded = isUserPreset() && currentName() == oldName;
		if (!library.rename(oldName, newName))
			return false;
		if (loaded)
			select(newName);
		else
			listChanged();
		if (onPresetRenamed)
			onPresetRenamed(oldName, newName);
		return true;
	}

	bool PresetManager::removeUser(const juce::String &name)
	{
		const bool loaded = isUserPreset() && currentName() == PresetLibrary::legalName(name);
		if (!library.remove(name))
			return false;
		if (loaded)
			setSelection(NO_PRESET, {});
		listChanged();
		return true;
	}

	// The files have moved in the list: the loaded one keeps its name and takes its new number.
	void PresetManager::listChanged()
	{
		const auto name = currentName();
		const auto own = library.names();
		if (factorySelected)
			setSelection(1 + own.size() + factoryNames().indexOf(name), name);
		else if (current > 0)
			setSelection(own.contains(name) ? 1 + own.indexOf(name) : NO_PRESET, own.contains(name) ? name : juce::String());
		if (onProgramsChanged)
			onProgramsChanged();
	}

	void PresetManager::showLoaded(const juce::String &name)
	{
		const int slot = factoryNames().indexOf(name);
		if (slot >= 0)
		{
			setSelection(1 + library.names().size() + slot, name);
			if (onProgramsChanged)
				onProgramsChanged();
			return;
		}
		if (name.isNotEmpty() && name != INIT_NAME)
		{
			select(name);
			return;
		}
		const int shown = name.isEmpty() ? NO_PRESET : 0;
		if (current == shown)
			return;
		setSelection(shown, name);
		if (onProgramsChanged)
			onProgramsChanged();
	}

	void PresetManager::select(const juce::String &name, bool notify)
	{
		const auto legal = PresetLibrary::legalName(name);
		const int index = library.names().indexOf(legal);
		setSelection(index >= 0 ? 1 + index : NO_PRESET, index >= 0 ? legal : juce::String());
		if (notify && onProgramsChanged)
			onProgramsChanged();
	}
}
