// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <atomic>
#include "core/feel/EchoEar.h"
#include "core/feel/FeelFigure.h"
#include "core/feel/FigureHold.h"
#include "core/feel/GaitHold.h"
#include "core/mix/InputConstants.hpp"
#include "core/feel/StopEar.h"
#include "core/feel/answer/FeelExchange.h"
#include "models/feel/Ensemble.hpp"
#include "models/feel/HalfTime.hpp"
#include "models/feel/Hush.hpp"
#include "models/feel/Pocket.hpp"
#include "models/feel/Pulse.hpp"
#include "models/feel/RhythmLean.hpp"
#include "models/sequencer/TransportState.hpp"

namespace instrument
{
	// The rhythm of the others, as each accompanist lets it into his own: the figure he takes up, how clear their pulse is, the moment they
	// stop dead. Each source keeps its own strokes: two figures are never mixed. Hands come before what is written, and a percussion that
	// follows leads nobody. Only what was played counts, never what an accompanist made of it. Audio thread; neither allocates nor waits.
	class FeelMirror
	{
	public:
		static constexpr int HANDS = SEQ_TRACKS + input::COUNT, SOURCES = HANDS + SEQ_TRACKS; // the hands on each track, the inputs, then the scores
		static constexpr double SILENT = -1.0e9; // see lean()

		void reset();
		void forget(int track); // it listens no more, or listens again
		// expected: where the song would stand if nothing had moved it, below 0 when it starts.
		void begin(const TransportState &transport, double expected);

		// quarter: of the song. at: seconds.
		void strike(int source, double at, double quarter, float strength);
		void grow(int source, float strength) { trails[static_cast<std::size_t>(source)].grow(strength); }
		void sound(int input, double at, double peak, double window) { stops[static_cast<std::size_t>(SEQ_TRACKS + input)].sound(at, peak, window); }
		void sounded(double at) // a stroke of an accompanist
		{
			heardMe = at;
			for (auto &echo : echoes)
				echo.played(at);
		}

		double untilBar(double quarter) const; // the next first beat of the song, in quarters
		void turn(double quarter, double secondsPerQuarter, const Ensemble &company); // figures change on a first beat only
		void step(double dt, double at, double quarter, double secondsPerQuarter, unsigned held, const Ensemble &company);

		// What the rhythm that is heard does to a written stroke, in odds of effort: SILENT when nobody plays any more. By itself, the figure:
		// what can be kept.
		double lean(int track, double quarter, double secondsPerQuarter, const Ensemble &company) const;
		double figureLean(int track, double quarter, const Ensemble &company) const;
		// How much later the added strokes come, on the scale of their ranks; whether a roll has its place.
		double later(int track, const Pulse &pulse, const Ensemble &company) const;
		bool letsRoll(int track, const Pulse &pulse, const Ensemble &company) const;
		Pulse pulse(int track, double quarter, double secondsPerQuarter, const Ensemble &company) const;
		bool quiet(int track, double quarter, const Ensemble &company) const;
		RhythmLean seen(int track, double quarter, double quartersOfAStep, const Ensemble &company) const; // quarter: of the first step
		unsigned identity(int track, const Ensemble &company) const { return holdOf(track, company).identity(); }
		void settle(int track, bool written) { settled[static_cast<std::size_t>(track)] = written; } // its score has the figure already
		int gait(int track) const { return gaits[static_cast<std::size_t>(track)].load(std::memory_order_relaxed); } // -1 half as fast, 1 twice: any thread
		void recede(int track, const HalfTime &which) { halves[static_cast<std::size_t>(track)] = which; }
		void recedeFrom(int track, double start) { halves[static_cast<std::size_t>(track)].start = start; }
		// The answer that is being played, in the time that never jumps, where `quarter` of the song stands at steady(quarter); nullptr if there is none.
		const Exchange *answer(double quarter) const { return exchange.current().going() && inTime(quarter) <= exchange.current().end + mirror::AFTER ? &exchange.current() : nullptr; }
		double steady(double quarter) const { return inTime(quarter); }
		enum class Floor { Shared, Answers, Leaves };
		Floor floor(int track) const { return floors[static_cast<std::size_t>(track)].load(std::memory_order_relaxed); } // who has it, as this one plays it: any thread
		int asker() const { return asks.load(std::memory_order_relaxed); } // the source that the answer goes to: any thread
		int mirrors(int track) const { return shown[static_cast<std::size_t>(track)].load(std::memory_order_relaxed); } // the source, or NOBODY: any thread

	private:
		static bool isHand(int source) { return source < HANDS; }
		static int leaderOf(int track, const Ensemble &company);
		const FigureHold &holdOf(int track, const Ensemble &company) const { return holds[static_cast<std::size_t>(leaderOf(track, company))]; }
		bool leads(int source, int track, const Ensemble &company) const;
		bool plays(int source, double since) const; // a stroke since then
		int busiest(int track, double since, double until, const Ensemble &company) const; // of the hands that lead it, or NOBODY
		void letGo(double now); // the answer is over, or was cut short: nobody stays silent for it
		void converse(double at, double now, double secondsPerQuarter, unsigned stopping, unsigned silenced, const Ensemble &company);
		void tell(double now, const Ensemble &company);
		static double opennessOf(int track, const Ensemble &company); // to an answer: of a musician
		bool hush(int track, double at, double quarter, double secondsPerQuarter, const Ensemble &company);
		double inTime(double quarter) const { return quarter + shift; } // of the time that never jumps
		long long cellOf(double quarter) const;

		std::array<FeelFigure, SOURCES> trails;
		std::array<HeardFigure, SOURCES> readings;
		std::array<Pocket, SOURCES> pockets;
		std::array<StopEar, HANDS> stops;
		std::array<EchoEar, input::COUNT> echoes;
		std::array<FigureHold, SEQ_TRACKS> holds; // one for each musician, kept by the first of his tracks
		std::array<Hush, SEQ_TRACKS> hushes;
		FeelExchange exchange;
		double heardMe = -1.0; // seconds: the last stroke of an accompanist
		std::array<std::atomic<Floor>, SEQ_TRACKS> floors{};
		std::atomic<int> asks{Exchange::NOBODY};
		std::array<bool, SEQ_TRACKS> settled{};
		std::array<GaitHold, SEQ_TRACKS> speeds; // as holds
		std::array<HalfTime, SEQ_TRACKS> halves;
		std::array<std::atomic<int>, SEQ_TRACKS> gaits{};
		std::array<std::atomic<int>, SEQ_TRACKS> shown{FigureHold::NOBODY, FigureHold::NOBODY, FigureHold::NOBODY, FigureHold::NOBODY, FigureHold::NOBODY, FigureHold::NOBODY};
		SequencerGrid grid;
		double shift = 0.0, origin = 0.0; // of the bars, in time
		bool anchored = false;
		long long bar = -1;
	};
}
