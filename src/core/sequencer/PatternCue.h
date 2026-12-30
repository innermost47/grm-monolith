// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "models/sequencer/SequencerData.h"

namespace instrument
{
	// Outside Live a pattern joins the current timeline immediately. In Live it starts at its first step on the next bar.
	// Other tracks keep their position. A scene brings all its patterns at once. The interface reads it in
	// SequencerData::heard. Audio thread, never allocates.
	class PatternCue
	{
	public:
		explicit PatternCue(SequencerData &sequencer) : data(sequencer) {}

		// The scene that plays from now on, and where in the song it starts (-1: silence). The one that plays already goes on.
		void enter(int scene, double origin = 0.0);
		// At a step: at a bar, a track goes to the pattern that was chosen for it. When the song goes back before a track came to its
		// own, it plays it from the start of the scene.
		unsigned turn(double ppq, bool bar); // bit of each track that changed pattern

		int scene() const { return current; }
		PatternId pattern(int track) const { return current < 0 ? PatternId{} : PatternId{current, track, tracks[static_cast<std::size_t>(track)].pattern}; }
		// Where in the song it starts, quarter notes.
		double origin(int track) const { return tracks[static_cast<std::size_t>(track)].origin; }
		// Its step, when the scene is at this one.
		int place(int track, int sceneStep, double ppq) const;
		// The bars of a scene, with the patterns that are heard when it is the one that plays.
		SequencerGrid grid(int scene) const;

	private:
		struct Track
		{
			int pattern = 0;
			double origin = 0.0;
			bool alone = false; // it came after its scene
		};
		void tell(int track) const;

		SequencerData &data;
		std::array<Track, SEQ_TRACKS> tracks;
		int current = -1;
		double start = 0.0; // of the scene, in the song
	};
}
