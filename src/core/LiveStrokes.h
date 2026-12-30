// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/PhrasePlayer.h"
#include "core/TripleBuffer.hpp"
#include "models/LiveStroke.hpp"
#include "models/LiveTurn.hpp"
#include "models/WrittenStroke.hpp"

namespace instrument
{
	// The strokes that Feel adds to the tracks that follow it. Each comes in its order as the energy rises, leaves the last come first as it
	// falls, and is the same one when it rises again. The score is always all there; with Feel off, there is nothing else. The modules of
	// one musician share one rhythm. Everything derives from the song and from what is heard: two renderings are the same. Audio thread,
	// never allocates; latest() is for the interface.
	class LiveStrokes
	{
	public:
		LiveStrokes(const SequencerData &sequencer, const PatternCue &playing, PhrasePlayer &itsPhrases) : data(sequencer), cue(playing), phrases(itsPhrases) {}

		void sync(double ppq); // the steps of the tracks have just been played, there
		// Renders the range through the phrases, split at every stroke. `transport` gives the position of sample 0 of the block.
		void render(Engine &engine, const OutputBuses &buses, const TransportState &transport, double sampleRate, int start, int count);
		void stop(Engine &engine);

		const LiveTurn &latest(int module) // one thread reads them
		{
			auto &turn = turns[static_cast<std::size_t>(module)];
			turn.consume();
			return turn.held();
		}

	private:
		static constexpr double NOTHING = -1.0;
		struct Place // where a track stands in what it plays
		{
			PatternId pattern;
			const Phrase *phrase = nullptr;
			SequencerGrid grid; // of the bars that are planned at once
			double loop = 0.0, position = 0.0, start = 0.0; // quarters; start: of those bars
			double step() const { return (position - start) / grid.quarters(); }
			double limit() const { return (loop - start) / grid.quarters(); }
		};
		struct Standing
		{
			PatternId pattern;
			int step = 0;
			double ppq = 0.0;
		};
		struct Part // of a musician, kept by the first of his modules
		{
			unsigned modules = 0;
			PatternId pattern;
			const Phrase *phrase = nullptr;
			SequencerGrid grid;
			double start = 0.0, loop = 0.0;
			int bar = -1, idea = 0, next = 0;
			bool risen = false;
			std::uint64_t score = 0; // what was written when it was planned
			double last = NOTHING;	 // steps, up to where it has been played
			LivePlan plan;
		};

		bool locate(int track, double ppq, Place &place) const;
		static bool drums(const Engine &engine, int module);
		unsigned hands(const Engine &engine, int module, const Place &place, double ppq) const; // the modules that play this rhythm with it
		void gather(const Engine &engine, int track, const Place &place, WrittenSheet &sheet) const;
		void prepare(Part &part, const Engine &engine, int leader, unsigned modules, const Place &place, double ppq, double secondsPerQuarter);
		void besides(Part &part, const Engine &engine, const Place &place, double ppq) const; // the track that the dice listen to
		double follow(int leader, unsigned modules, const Place &place, Engine &engine, double ppq, double secondsPerQuarter); // quarters until the next one
		bool isWritten(const LiveStroke &one, const Part &part) const; // since it was planned
		void publish(const Part &part);
		void forget(Part &part);

		const SequencerData &data;
		const PatternCue &cue;
		PhrasePlayer &phrases;
		std::array<Standing, SEQ_TRACKS> standing;
		std::array<Part, NUM_MODULES> parts;
		std::array<double, NUM_MODULES> lifts{NOTHING, NOTHING, NOTHING, NOTHING}; // where in the song the hand leaves the stroke it added
		std::array<TripleBuffer<LiveTurn>, NUM_MODULES> turns;
		unsigned stamp = 0;
	};
}
