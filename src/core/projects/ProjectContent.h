// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <map>
#include <vector>
#include <juce_core/juce_core.h>
#include "models/scenes/SceneSound.hpp"

class GrmMonolithAudioProcessor;

namespace instrument
{
	// What the artist wrote in a project, at one moment. To look at another scene, to let it play or to hear the metronome does
	// not change it. Thread of the interface.
	class ProjectContent
	{
	public:
		explicit ProjectContent(GrmMonolithAudioProcessor &processor);
		bool operator==(const ProjectContent &other) const;
		bool operator!=(const ProjectContent &other) const { return !(*this == other); }

	private:
		using Sounds = std::vector<SceneSound>;
		static bool same(const SceneSound &a, const SceneSound &b); // to the rounding of a knob
		static bool holds(const Sounds &sounds, const SceneSound &one);

		juce::String written;			  // the sequences, what the controllers do, the look
		std::map<int, SceneSound> scenes; // the sound of those where something is written
		Sounds others;					  // what none of these has: under the hands, or left by a scene that is blank again
	};
}
