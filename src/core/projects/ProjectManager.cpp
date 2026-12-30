// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/projects/ProjectManager.h"
#include "core/projects/AppFolders.h"
#include <algorithm>
#include "PluginProcessor.h"
#include "core/modules/ModulePower.hpp"
#include "core/modules/ParameterRegistry.h"
#include "core/projects/ProjectBuilder.h"
#include "core/projects/ViewMemory.h"

namespace instrument
{
	namespace
	{
		constexpr const char *FILE_KEY = "projectFile", *UNSAVED_KEY = "projectUnsaved", *RECENT_KEY = "recentProjects", *VIEW_KEY = "projectKeepsView";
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

	ProjectManager::ProjectManager(GrmMonolithAudioProcessor &owner, juce::PropertySet &with)
		: processor(owner), settings(with), current(fileAt(with.getValue(FILE_KEY))), saved(owner), kept(saved)
	{
		const bool gone = hasFile() && !current.existsAsFile(); // moved or deleted since: what it held is only in the window
		if (gone)
			current = juce::File();
		if (!settings.containsKey(SESSION_KEY))
			settle({});
		else // up to 0.6.4, a session without a file never said whether it was saved
			leftUnsaved = gone || settings.getBoolValue(UNSAVED_KEY, !hasFile());
		startTimer(KEEP_EVERY);
	}

	void ProjectManager::settle(const juce::File &file)
	{
		current = file;
		saved = ProjectContent(processor);
		leftUnsaved = false;
		++settles;
		keep();
	}

	// As JUCE does when the application closes, but with its file and its state beside it: a session that comes back under the name
	// of another project would be written over it.
	void ProjectManager::keep()
	{
		processor.syncSceneSound();
		juce::MemoryBlock session;
		processor.getStateInformation(session);
		kept = ProjectContent(processor);
		settings.setValue(SESSION_KEY, session.toBase64Encoding());
		settings.setValue(FILE_KEY, pathOf(current));
		settings.setValue(UNSAVED_KEY, leftUnsaved || kept != saved);
		if (auto *file = dynamic_cast<juce::PropertiesFile *>(&settings))
			file->saveIfNeeded();
	}

	void ProjectManager::timerCallback()
	{
		if (!juce::ModifierKeys::getCurrentModifiers().isAnyMouseButtonDown() && ProjectContent(processor) != kept)
			keep();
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
		processor.syncSceneSound();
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
		processor.syncSceneSound();
		settle(source.hasFileExtension(FILE_EXTENSION) ? source : juce::File()); // an older state is not written over
		if (hasFile())
			remember();
		return true;
	}

	void ProjectManager::start(const ProjectStart &start)
	{
		ProjectBuilder(processor).build(start);
		settle({});
	}

	bool ProjectManager::start(const DemoSong &song)
	{
		if (!ProjectBuilder(processor).build(song))
			return false;
		settle({});
		processor.playWhenSolved();
		return true;
	}

	void ProjectManager::discard()
	{
		if (!hasFile() || !open(current))
			start(ProjectStarts::all().front());
	}

	bool ProjectManager::keepsView() const { return settings.getBoolValue(VIEW_KEY, true); }
	void ProjectManager::keepView(bool keep) { settings.setValue(VIEW_KEY, keep); }

	juce::File ProjectManager::folder() const { return hasFile() ? current.getParentDirectory() : defaultFolder(); }

	juce::File ProjectManager::defaultFolder()
	{
		return AppFolders::documents().getChildFile("Projects");
	}
}
