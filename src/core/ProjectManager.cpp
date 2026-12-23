// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/ProjectManager.h"
#include <algorithm>
#include "PluginProcessor.h"
#include "core/KnobWriter.h"
#include "core/ModulePower.hpp"
#include "core/ModuleSounds.h"
#include "core/ParameterRegistry.h"
#include "core/SessionState.h"
#include "core/ViewMemory.h"

namespace instrument
{
	namespace
	{
		constexpr const char *FILE_KEY = "projectFile", *SAVED_KEY = "projectSaved", *RECENT_KEY = "recentProjects", *VIEW_KEY = "projectKeepsView";
		constexpr const char *SESSION_KEY = "filterState"; // where JUCE keeps the state of the application (StandalonePluginHolder)
		constexpr const char *ENTRY = "PROJECT", *PATH = "path", *OPENED = "opened", *VIEW = "view", *BODIES = "bodies";

		juce::String pathOf(const juce::File &file) { return file == juce::File() ? juce::String() : file.getFullPathName(); }

		juce::File fileAt(const juce::String &path) { return juce::File::isAbsolutePath(path) ? juce::File(path) : juce::File(); }

		unsigned bodiesOf(juce::AudioProcessorValueTreeState &state)
		{
			unsigned bodies = 0;
			for (int m = 0; m < NUM_MODULES; ++m)
			{
				const juce::String prefix(ParameterRegistry::modulePrefix(m));
				const auto read = [&](const char *id) { return state.getRawParameterValue(prefix + id)->load(); };
				if (power::soundingBody(read(power::ID), juce::roundToInt(read("geom"))) != GEOM_OFF)
					bodies |= 1u << m;
			}
			return bodies;
		}
	}

	ProjectManager::ProjectManager(GrmMonolithAudioProcessor &owner, juce::PropertySet &kept)
		: processor(owner), settings(kept), current(fileAt(kept.getValue(FILE_KEY))), saved(kept.getValue(SAVED_KEY).getLargeIntValue())
	{
		if (hasFile() && !current.existsAsFile())
			current = juce::File(); // moved or deleted since: what it held is still in the window
		if (!settings.containsKey(SAVED_KEY) && !settings.containsKey(SESSION_KEY)) // a window that comes from before the projects was never saved
			settle({});
	}

	juce::int64 ProjectManager::fingerprint() const
	{
		const auto look = processor.viewState().look.read();
		auto session = processor.sessionXml();
		SessionState::forgetView(*session); // to look at another page is not to change the project; to dress it otherwise is
		auto text = session->toString(juce::XmlElement::TextFormat().singleLine().withoutHeader()) + juce::String(look.skin);
		for (const int skin : look.skins)
			text << ' ' << skin;
		return text.hashCode64();
	}

	void ProjectManager::settle(const juce::File &file)
	{
		current = file;
		saved = fingerprint();
		settings.setValue(FILE_KEY, pathOf(current));
		settings.setValue(SAVED_KEY, saved);
	}

	void ProjectManager::remember()
	{
		auto list = recent();
		list.erase(std::remove_if(list.begin(), list.end(), [this](const RecentProject &p) { return p.file == current; }), list.end());
		list.insert(list.begin(), {current, juce::Time::getCurrentTime(), processor.viewState().shown(), bodiesOf(processor.getAPVTS())});
		juce::XmlElement xml(RECENT_KEY);
		for (std::size_t i = 0; i < std::min<std::size_t>(list.size(), MOST_RECENT); ++i)
		{
			auto *entry = xml.createNewChildElement(ENTRY);
			entry->setAttribute(PATH, pathOf(list[i].file));
			entry->setAttribute(OPENED, juce::String(list[i].opened.toMilliseconds()));
			entry->setAttribute(VIEW, static_cast<int>(list[i].view));
			entry->setAttribute(BODIES, static_cast<int>(list[i].bodies));
		}
		settings.setValue(RECENT_KEY, &xml);
	}

	std::vector<RecentProject> ProjectManager::recent() const
	{
		std::vector<RecentProject> found;
		if (const auto xml = settings.getXmlValue(RECENT_KEY))
			for (const auto *entry : xml->getChildWithTagNameIterator(ENTRY))
			{
				const auto file = fileAt(entry->getStringAttribute(PATH));
				if (file.existsAsFile())
					found.push_back({file, juce::Time(entry->getStringAttribute(OPENED).getLargeIntValue()),
									 static_cast<MainView>(juce::jlimit(0, static_cast<int>(MainView::Count) - 1, entry->getIntAttribute(VIEW))),
									 static_cast<unsigned>(entry->getIntAttribute(BODIES))});
			}
		return found;
	}

	void ProjectManager::forget(const juce::File &project)
	{
		if (const auto xml = settings.getXmlValue(RECENT_KEY))
		{
			for (auto *entry : xml->getChildWithTagNameIterator(ENTRY))
				if (fileAt(entry->getStringAttribute(PATH)) == project)
				{
					xml->removeChildElement(entry, true);
					break;
				}
			settings.setValue(RECENT_KEY, xml.get());
		}
	}

	bool ProjectManager::saveAs(const juce::File &target)
	{
		if (target == juce::File() || !target.getParentDirectory().createDirectory())
			return false;
		processor.syncPatternSound();
		if (!processor.sessionXml()->writeTo(target))
			return false;
		settle(target);
		remember();
		return true;
	}

	bool ProjectManager::open(const juce::File &source)
	{
		auto session = juce::XmlDocument::parse(source);
		juce::MemoryBlock data;
		if (session == nullptr && source.loadFileAsData(data)) // saved by the Options menu, up to 0.6.4
			session = juce::AudioProcessor::getXmlFromBinary(data.getData(), static_cast<int>(data.getSize()));
		if (session == nullptr)
			return false;
		auto &view = processor.viewState();
		const auto shown = ViewMemory::toXml(view);
		if (!processor.restore(*session))
			return false;
		processor.getSequencerData().isPlaying.store(false);
		if (!keepsView())
		{
			const auto look = view.look.read();
			ViewMemory::fromXml(*shown, view);
			view.look.write(look);
		}
		processor.syncPatternSound();
		settle(source.hasFileExtension(FILE_EXTENSION) ? source : juce::File()); // an older state is not written over
		if (hasFile())
			remember();
		return true;
	}

	void ProjectManager::start(const ProjectStart &start)
	{
		// The controllers stay on the desk: what they turn is learned once.
		auto parameters = processor.getAPVTS().copyState();
		for (const auto &def : ParameterRegistry::definitions())
			if (auto child = parameters.getChildWithProperty(APVTS_PARAM_ID, juce::String(def.id)); child.isValid())
				child.setProperty(APVTS_PARAM_VALUE, def.defaultValue, nullptr);
		processor.restore(*SessionState::compose(*parameters.createXml(), *std::make_unique<SequencerData>()->toXml(), *processor.getMidiLearnManager().toXml(),
												 *ViewMemory::toXml(ViewState{}), {}, false));
		processor.getSequencerData().isPlaying.store(false);
		auto &state = processor.getAPVTS();
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			const auto &from = start.instruments[static_cast<std::size_t>(m)];
			const KnobWriter knobs(state, ParameterRegistry::modulePrefix(m), &processor.knobRests());
			if (const auto sound = from.preset != nullptr ? ModuleSounds::ofPreset(from.preset, from.module) : std::nullopt)
			{
				ModuleSounds::apply(state, processor.knobRests(), m, *sound);
				knobs.place("pan", ProjectStarts::PANS[m]);
			}
			else
				knobs.place("geom", GEOM_OFF);
		}
		processor.syncPatternSound();
		processor.getPresetManager().restoreDirty(false);
		settle({});
	}

	bool ProjectManager::keepsView() const { return settings.getBoolValue(VIEW_KEY, true); }
	void ProjectManager::keepView(bool keep) { settings.setValue(VIEW_KEY, keep); }

	juce::File ProjectManager::folder() const { return hasFile() ? current.getParentDirectory() : defaultFolder(); }

	juce::File ProjectManager::defaultFolder()
	{
		return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("GRM Monolith").getChildFile("Projects");
	}
}
