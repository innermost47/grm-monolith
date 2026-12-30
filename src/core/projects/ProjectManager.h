// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include <juce_data_structures/juce_data_structures.h>
#include "core/projects/ProjectContent.h"
#include "core/projects/ProjectStarts.h"
#include "models/projects/DemoSong.hpp"
#include "models/projects/RecentProject.hpp"

class GrmMonolithAudioProcessor;

namespace instrument
{
	// The project of the standalone application: all that a session keeps, in a file of its own. Inside a DAW the DAW keeps it.
	// The session itself is kept in the settings of the application, with the file it belongs to and whether it holds work that is
	// not in it: whatever stops the application, it comes back as it was. Message thread only.
	class ProjectManager final : private juce::Timer
	{
	public:
		// `settings`: of the application. The project of the last time is found there.
		ProjectManager(GrmMonolithAudioProcessor &processor, juce::PropertySet &settings);

		const juce::File &file() const { return current; } // none until it is saved once
		bool hasFile() const { return current != juce::File(); }
		juce::String name() const { return hasFile() ? current.getFileNameWithoutExtension() : juce::String("Untitled"); }
		// Against its file, or against what it started from. Looks at everything the project holds: not at every frame.
		bool isModified() const { return leftUnsaved || ProjectContent(processor) != saved; }
		int settled() const { return settles; } // grows each time the project and its file say the same

		bool save() { return saveAs(current); }
		bool saveAs(const juce::File &target);
		bool open(const juce::File &source); // false when it is not a project of GRMi Monolith; nothing has changed then
		void start(const ProjectStart &start);
		bool start(const DemoSong &song); // it has no file of its own: saving it asks for one
		void discard();					  // back to its file or, when there is none that can be read, to an empty project
		void keep();					  // the session, now, in the settings: the application may end

		// Those whose file is still there, the latest first.
		std::vector<RecentProject> recent() const;
		void forget(const juce::File &project);

		// Whether opening a project also brings back the view it was left on.
		bool keepsView() const;
		void keepView(bool keep);

		juce::File folder() const; // where the last one is, or the usual place
		static juce::File defaultFolder();
		static constexpr const char *FILE_EXTENSION = ".grmproject";
		static constexpr int MOST_RECENT = 12;

	private:
		static constexpr int KEEP_EVERY = 20 * 1000; // ms, when something has changed
		void timerCallback() override;
		void settle(const juce::File &file); // this project is now the one of `file`
		void remember();

		GrmMonolithAudioProcessor &processor;
		juce::PropertySet &settings;
		juce::File current;
		ProjectContent saved, kept; // as its file holds it; as the settings do
		bool leftUnsaved = false;	// the last session ended with work that is in no file
		int settles = 0;
	};
}
