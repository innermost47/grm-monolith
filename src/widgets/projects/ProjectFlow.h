// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <functional>
#include <memory>
#include "core/projects/ProjectManager.h"
#include "widgets/projects/FileQuestion.h"
#include "widgets/shell/Modal.h"

// What a hand asks of the project of the standalone, with the question each of them takes: nothing is lost without a word.
class ProjectFlow
{
public:
	using Then = std::function<void()>;
	ProjectFlow(instrument::ProjectManager &project, std::function<void(std::unique_ptr<Modal>)> present);

	Then onChange; // another project is in the window
	instrument::ProjectManager &getProject() { return project; }

	void save(Then then = {}); // in its file; asks for one the first time
	void saveAs(Then then = {});
	void open(); // asks which file
	void open(const juce::File &file);
	void start(const instrument::ProjectStart &start);
	void start(const instrument::DemoSong &song);
	void resume(Then then); // the home that opened with the application is left: what lies behind it is the session of the last time
	void close(Then then); // the window closes: what is not wanted does not come back the next time

private:
	void leave(Then then, Then discard); // offers to save what `then` would lose
	void changed();
	void tell(const juce::String &title, const juce::String &message);

	instrument::ProjectManager &project;
	std::function<void(std::unique_ptr<Modal>)> present;
	FileQuestion files;
};
