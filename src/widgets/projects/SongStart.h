// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include "models/projects/DemoSong.hpp"
#include "widgets/projects/ProjectFlow.h"
#include "widgets/shell/UiContext.h"

// A song takes the place of what stands in the window, once that is safe: the standalone offers to save it, a DAW is asked,
// for the session belongs to its project and only the DAW can bring it back.
class SongStart
{
public:
	SongStart(UiContext &context, ProjectFlow *projects, std::function<void()> onSession); // no project inside a DAW
	void play(const instrument::DemoSong &song) const;

private:
	UiContext &ui;
	ProjectFlow *const flow;
	const std::function<void()> changed; // another session is in the window
};
