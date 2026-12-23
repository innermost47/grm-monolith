// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include <juce_data_structures/juce_data_structures.h>
#include "core/ProjectStarts.h"
#include "models/DemoSong.hpp"
#include "models/RecentProject.hpp"

class GrmMonolithAudioProcessor;

namespace instrument
{
	// The project of the standalone application: all that a session keeps, in a file of its own. Inside a DAW the DAW keeps it.
	// Message thread only.
	class ProjectManager
	{
	public:
		// `settings`: of the application. The project of the last time is found there, with whether it was saved.
		ProjectManager(GrmMonolithAudioProcessor &processor, juce::PropertySet &settings);

		const juce::File &file() const { return current; } // none until it is saved once
		bool hasFile() const { return current != juce::File(); }
		juce::String name() const { return hasFile() ? current.getFileNameWithoutExtension() : juce::String("Untitled"); }
		// Against its file, or against what it started from. Looks at everything the project holds: not at every frame.
		bool isModified() const { return fingerprint() != saved; }

		bool save() { return saveAs(current); }
		bool saveAs(const juce::File &target);
		bool open(const juce::File &source); // false when it is not a project of GRMi Monolith; nothing has changed then
		void start(const ProjectStart &start);
		bool start(const DemoSong &song); // it has no file of its own: saving it asks for one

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
		juce::int64 fingerprint() const;
		void settle(const juce::File &file); // this project is now the one of `file`
		void remember();

		GrmMonolithAudioProcessor &processor;
		juce::PropertySet &settings;
		juce::File current;
		juce::int64 saved = 0;
	};
}
