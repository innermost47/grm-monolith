// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/projects/ProjectStarts.h"
#include "models/projects/DemoSong.hpp"

class GrmMonolithAudioProcessor;

namespace instrument
{
	// Puts a whole new session in the window: a single active module, some instruments side by side, or a song. The controllers stay on
	// the desk: what they turn is learned once. Message thread only.
	class ProjectBuilder
	{
	public:
		explicit ProjectBuilder(GrmMonolithAudioProcessor &owner) : processor(owner) {}
		void build(const ProjectStart &start);
		bool build(const DemoSong &song); // false when it cannot be read: nothing has changed then

	private:
		void clear(const juce::XmlElement *sequencer);
		void settle();
		GrmMonolithAudioProcessor &processor;
	};
}
