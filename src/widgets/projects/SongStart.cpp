// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/projects/SongStart.h"
#include "PluginProcessor.h"
#include "core/projects/ProjectBuilder.h"

SongStart::SongStart(UiContext &context, ProjectFlow *projects, std::function<void()> onSession) : ui(context), flow(projects), changed(std::move(onSession)) {}

void SongStart::play(const instrument::DemoSong &song) const
{
	if (flow != nullptr)
		return flow->start(song); // which tells its own change
	ui.present(Modal::choice("Load \"" + song.name + "\"?", "It takes the place of the sounds and of the sequences of this instance. The artist starts it with the play button of the DAW, at " +
		juce::String(juce::roundToInt(song.bpm)) + " BPM.", "Load", [&processor = ui.processor, &song, told = changed]
	{
		if (instrument::ProjectBuilder(processor).build(song))
			told();
	}));
}
