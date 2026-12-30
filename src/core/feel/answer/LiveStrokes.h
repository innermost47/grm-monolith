// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <atomic>
#include "core/rolls/PhrasePlayer.h"
#include "core/rolls/RollTurn.h"
#include "core/feel/answer/StrokeTiming.h"
#include "core/engine/TripleBuffer.hpp"
#include "models/feel/answer/ComingStroke.hpp"
#include "models/drums/DrumPad.hpp"
#include "models/feel/answer/LiveStroke.hpp"
#include "models/feel/answer/LiveTurn.hpp"
#include "models/feel/RhythmFigure.hpp"
#include "models/feel/answer/StrokeSpot.hpp"
#include "models/feel/answer/WrittenStroke.hpp"

namespace instrument
{
	// The strokes that Feel adds to the tracks that follow it. Each comes in its order as the energy rises, leaves the last come first as it
	// falls, and is the same one when it rises again. The score is always all there; with Feel off, there is nothing else. The modules of
	// one musician share one rhythm. Added or written, his strokes land where his hands put them, beside the grid (StrokeTiming): each is
	// decided timing::LEAD before its place, so that it can come early. Everything derives from the song and from what is heard: two
	// renderings are the same. Audio thread, never allocates; latest() is for the interface.
	class LiveStrokes
	{
	public:
		LiveStrokes(const SequencerData &sequencer, const PatternCue &playing, PhrasePlayer &itsPhrases) : data(sequencer), cue(playing), phrases(itsPhrases) {}

		void sync(double ppq); // the steps of the tracks have just been played, there
		// Renders the range through the phrases, split at every stroke. `transport` gives the position of sample 0 of the block.
		void render(Engine &engine, const OutputBuses &buses, const TransportState &transport, double sampleRate, int start, int count);
		void stop(Engine &engine);
		// These modules have the figure in their score now: it is not to be played twice. Any thread.
		void settle(unsigned modules) { kept.fetch_or(modules); }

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
			int bar = -1, idea = 0, next = 0, coming = 0; // coming: the next one in `written`
			bool risen = false;
			std::uint64_t score = 0; // what was written when it was planned
			std::uint64_t lean = 0, leaned = 0;	   // the figure it was planned with, and how open the modules were to it
			RhythmFigure figure, settled;		   // the last one, and the one that the artist has kept
			int gait = 0, settledGait = 0;
			std::uint64_t settledScore = 0;		   // the score that has it
			bool settling = false;
			double last = NOTHING;	 // steps, up to where it has been played
			LivePlan plan;
			WrittenSheet written;
			StrokeTiming timing;
			RollTurn rolls;
		};

		struct Entrance // of a musician whose track waits for its bar
		{
			unsigned modules = 0;
			double start = 0.0; // of the bar that he plays in, quarters
			double last = NOTHING;
			int next = 0;
			LivePlan plan; // its last stroke is the first beat that he leads to
		};
		struct Solo // of whoever answers a phrase that has stopped dead (FeelExchange)
		{
			unsigned modules = 0, stamp = 0; // his; of the exchange
			int next = 0;
			LivePlan plan; // in the quarters of the exchange
			StrokeTiming timing;
			std::array<std::array<LiveTurn::Note, Exchange::MOST>, NUM_MODULES> seen{}; // of each module, in its pattern
			std::array<int, NUM_MODULES> shown{};
		};
		using Spots = std::array<StrokeSpot, NUM_MODULES * DRUM_PADS>;

		bool enters(const Engine &engine, int module) const;
		unsigned entering(const Engine &engine, int module) const; // the modules that come in with it, under the same hands
		double enter(int leader, unsigned modules, Engine &engine, const TransportState &transport, double ppq, double secondsPerQuarter); // quarters until the next one
		bool land(int leader, Engine &engine, double ppq, double quartersOfAStep); // on the first beat, unless something is written there
		double answer(Engine &engine, const TransportState &transport, double now, double ahead, double secondsPerQuarter); // quarters until its next stroke
		void begin(const Exchange &asked, Engine &engine, double secondsPerQuarter);
		void leaveFloor(); // the answer is over: it goes out of sight
		void show(unsigned modules);
		int keyOf(int module) const; // the first that is written
		int spotsOf(const Engine &engine, int leader, unsigned modules, Spots &spots) const; // from the deepest to the lightest, the wide heads before the narrow ones
		bool locate(int track, double ppq, Place &place) const;
		static bool drums(const Engine &engine, int module);
		unsigned hands(const Engine &engine, int module, const Place &place, double ppq) const; // the modules that play this rhythm with it
		void gather(const Engine &engine, int track, const Place &place, WrittenSheet &sheet) const;
		void prepare(Part &part, Engine &engine, int leader, unsigned modules, const Place &place, double ppq, double behind, double secondsPerQuarter);
		bool settle(Part &part, Engine &engine, std::uint64_t nuance);
		void remember(const Part &part); // what was heard, before another plan
		void recall(Part &part, bool samePlan) const;
		void besides(Part &part, const Engine &engine, const Place &place, double ppq) const; // the track that the dice listen to
		// `place` is where it stands at `ahead`, a little after `now`. Quarters until the next one is to be decided.
		double follow(int leader, unsigned modules, const Place &place, Engine &engine, double now, double ahead, double secondsPerQuarter, double perSample, bool landed);
		bool isPlayed(const LiveStroke &one, Part &part, const Engine &engine, double fullness, double crowd, double moved, bool rolls, double quarter, double ofAStep);
		void hand(const WrittenStroke &one, Part &part, Engine &engine, double place, double due, double now, double perSample);
		bool isHeard(const Engine &engine, int module) const;
		void await(const ComingStroke &one);
		double strikeComing(Engine &engine, double now, double perSample); // those whose time has come; quarters until the next one
		void dropComing(unsigned modules);
		bool isWritten(const LiveStroke &one, const Part &part) const; // since it was planned
		void publish(const Part &part);
		void forget(Part &part);

		const SequencerData &data;
		const PatternCue &cue;
		PhrasePlayer &phrases;
		std::array<Standing, SEQ_TRACKS> standing;
		std::array<Part, NUM_MODULES> parts;
		LivePlan lastPlan;
		WrittenSheet lastWritten;
		std::atomic<unsigned> kept{0};
		std::array<Entrance, NUM_MODULES> entrances;
		Solo solo;
		std::array<double, NUM_MODULES> lifts{NOTHING, NOTHING, NOTHING, NOTHING}; // where in the song the hand leaves the stroke it added
		std::array<ComingStroke, 32> waiting;
		int waits = 0;
		std::array<TripleBuffer<LiveTurn>, NUM_MODULES> turns;
		unsigned stamp = 0;
	};
}
