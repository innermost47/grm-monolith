// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <utility>
#include "core/rolls/PhraseTrail.h"
#include "core/feel/FeelEnergy.h"
#include "core/feel/FeelHistory.h"
#include "core/feel/FeelListener.h"
#include "core/feel/FeelMirror.h"
#include "core/feel/FeelNetwork.h"
#include "core/feel/PaintWaves.h"
#include "core/feel/FeelSource.h"
#include "core/feel/HandEar.h"
#include "core/mix/InputConstants.hpp"
#include "core/feel/InputEar.h"
#include "models/feel/FeelInput.hpp"
#include "models/feel/FeelManner.hpp"
#include "models/mix/StereoOutput.hpp"
#include "core/tuning/MusicalScales.h"
#include "core/feel/PocketEar.h"
#include "core/feel/answer/TimingConstants.hpp"
#include "core/rolls/RollConstants.hpp"
#include "models/sequencer/TransportState.hpp"
#include "models/feel/FeelMotion.hpp"

namespace instrument
{
	// Each track listens for itself, or does not. It hears what the hands, the mouse and the inputs do elsewhere, never its own part.
	// Written attacks give context and lead the energy when nobody plays. Only live gestures lead the harmony. The painted lines move beside all
	// this, even when nobody listens (PaintWaves).
	class AttackField
	{
	public:
		static constexpr int ROOM = SEQ_TRACKS; // has no part of its own: it hears everybody
		static constexpr int SOURCES = SEQ_TRACKS + input::COUNT;
		static constexpr unsigned EVERYONE = (1u << SEQ_TRACKS) - 1u;
		explicit AttackField(const std::atomic<int> *key = nullptr, const std::atomic<int> *mode = nullptr);
		bool enabled() const { return listening.load() != 0; }
		bool hears(int track) const { return track == ROOM ? enabled() : (listening.load() >> track & 1u) != 0; }
		// The tracks that listen, one bit each. One that joins or leaves starts afresh, the others go on.
		void listen(unsigned tracks);

		void begin(const TransportState &transport, double rate);

		void reset();

		void advance(int count);

		// The tracks that one musician plays with this one, itself included: he hears none of them, and has one energy.
		void share(int track, unsigned with);
		// drum: it is a percussion. open: how much of the rhythm of the others it lets into its own, 1 as a natural musician (FeelMirror).
		// answers: how willingly it answers a phrase that stops dead, 0 to 1 (FeelExchange).
		void join(int track, bool drum, double open, double answers = 0.0);
		void behave(const FeelManner &how) { manner = how; }
		void stretch(int track, const FeelRange &range) { ranges[track] = range; }
		// How much what is played there moves the others, by hand or written: 0 not at all, 1 as it is. Its rhythm is heard all the same.
		void carry(int source, double share) { carries[source] = share; } // a track, or an input after them
		// How much what the others play moves it: 0 leaves it at rest, 1 as it is.
		void heed(int track, double share) { heeds[track] = share; }
		// Where the strokes of a track settle when nobody leads: 0 as written, or beside a drone.
		void settleAt(int track, double odds) { rests[track] = odds; }

		void calibrate(int strip, FeelInput setting) { settings[strip] = setting; }
		float meter(int strip) const { return meters[strip].load(std::memory_order_relaxed); }
		// From the darkest (-1) to the brightest (1) this input has been.
		float colour(int strip) const { return tints[strip].load(std::memory_order_relaxed); }
		void collect(int strip, const StereoOutput &sound);

		// Whether what the hands play on a track is heard by its sound (collectHands), or only by the force of the keys: a sound that is
		// not theirs alone would make the accompanists listen to themselves.
		void hearSound(int track, bool sound);
		// Another instrument sits there: how loud it is, is to be learnt.
		void change(int track);
		bool hearsSound(int track) const { return bySound[track]; }
		void collectHands(int track, double left, double right) { handEars[track].add(left, right); }

		// Keep measuring while stopped. Only a physical rise can start a gesture,
		// so turning up sensitivity on a held note cannot retrigger it.
		void hear(int offset);

		void touch(int note, float strength, unsigned tracks, bool midi, bool pitched = true);

		void pedal(unsigned tracks, bool down, bool all = false);

		void release(unsigned tracks) { pedal(tracks, false, true); }

		template <typename Accept>
		int pitch(int track, int writtenKey, Accept accept)
		{
			if (!active || !hears(track))
				return writtenKey;
			const auto *mode = scale ? &MusicalScales::all()[static_cast<std::size_t>(scale->load())] : nullptr;
			const int tonic = root ? root->load() : 0;
			unsigned playable = 0, degrees = 0;
			for (int k = std::max(MIDI_NOTE_MIN, writtenKey - feel::REACH); k <= std::min(MIDI_NOTE_MAX, writtenKey + feel::REACH); ++k)
			{
				const auto bit = 1u << (k % OCTAVE_SEMITONES);
				if (accept(k))
					playable |= bit;
				if (!mode || mode->has(k - tonic))
					degrees |= bit;
			}
			return network.resolve(track, hands[track], writtenKey, playable, degrees, now(), response);
		}

		int soundingPitch(int track) const { return network.last(track); }
		// Where a line painted with Animate goes, in semitones. A track always moves by its own strokes, by those of the others as far as it follows.
		double motion(double fraction, int track) const { return paint.motion(track, fraction); }
		bool stirs(int track) const { return paint.stirs(track); }

		// A written attack, as it was written: it moves the others, whether its own track listens or not.
		void accent(int track, float strength, bool melody = false);
		// A track or Feel has made a module sound: a microphone may hear it.
		void sounded();

		// The rhythm of the others, for the hands that play the tracks (LiveStrokes). Quarters of the song, that may be a little ahead.
		double untilBar(double at) const { return rhythm->untilBar(at); }
		void turnBar(double at);
		Pulse pulse(int track, double at) const { return follows(track) ? rhythm->pulse(track, at, 1.0 / tempo, company) : Pulse{}; }
		double later(int track, const Pulse &pulse) const { return follows(track) ? rhythm->later(track, pulse, company) : 0.0; }
		bool letsRoll(int track, const Pulse &pulse) const { return !follows(track) || rhythm->letsRoll(track, pulse, company); }
		bool quiet(int track, double at) const { return follows(track) && rhythm->quiet(track, at, company); }
		bool willing(int track) const { return hears(track) && company.answersAlone(track); }
		const Exchange *answer(double at) const { return active && tempo > 0.0 ? rhythm->answer(at) : nullptr; }
		double steady(double at) const { return rhythm->steady(at); }
		FeelMirror::Floor floor(int track) const { return rhythm->floor(track); } // any thread, as asker()
		int asker() const { return rhythm->asker(); }
		RhythmLean figure(int track, double at, double ofAStep) const { return follows(track) ? rhythm->seen(track, at, ofAStep, company) : RhythmLean{}; }
		unsigned figureIdentity(int track) const { return rhythm->identity(track, company); }
		double lean(int track, double at) const { return follows(track) ? rhythm->lean(track, at, 1.0 / tempo, company) : 0.0; }
		double leanNow(int track) const { return lean(track, here()); }
		double figureLean(int track, double at) const { return follows(track) ? rhythm->figureLean(track, at, company) : 0.0; }
		void settleFigure(int track, bool written) { rhythm->settle(track, written); }
		int gait(int track) const { return rhythm->gait(track); } // of its musician: -1 half as fast, 1 twice as fast; any thread
		void recede(int track, const HalfTime &which) { rhythm->recede(track, which); }
		void recedeFrom(int track, double start) { rhythm->recedeFrom(track, start); }
		int mirrors(int track) const { return rhythm->mirrors(track); } // the source whose figure it plays with, or FigureHold::NOBODY: any thread

		// What a machine adds between a hand and what it hears of the song, in seconds; unknown in a host.
		void delayed(double byHand, double throughInput);
		// Where those that a track hears put their strokes against the grid. barOrigin: quarters.
		Pocket pocket(int track, const SequencerGrid &grid, double barOrigin) const;
		// How much of the last beat the others fill: 0 they leave room, 1 they are everywhere.
		double crowd(int track) const;
		double rising(int track) const { return active && hears(track) ? energies[track].rising() : 0.0; }

		double time() const { return clock.load(std::memory_order_relaxed); }
		bool performing() const { return active; }
		bool sustaining(int track = ROOM) const { return listeners[track].holds(held); }
		// The listening window can only be opened by a live gesture. Written
		// accents can move a curve, never extend the window or start a reply.
		bool present(int track = ROOM) const { return active && hears(track) && listeners[track].present(now(), response, held); }

		// How far from the written nuance the strokes of a track are carried, in odds of effort: 0 leaves them as they are.
		double lift(int track = ROOM) const { return active && hears(track) ? ranges[track].at(energies[track].odds()) : 0.0; }
		// How much more than what is written it calls for: 0 as written, 1 at the fullest.
		double fullness(int track) const { return std::clamp((FeelRange::effort(lift(track)) - 0.5) / (feel::MOST - 0.5), 0.0, 1.0); }
		// The same from 0 to 1, for an answer that is written nowhere.
		double drive(int track = ROOM) const { return std::clamp(0.5 + 0.5 * lift(track) / feel::LIFT, 0.0, 1.0); }
		const FeelSource &source(int s) const { return sources[s]; }
		const FeelSource &score(int track) const { return scores[track]; }
		const FeelHistory &past() const { return *history; }

		// Every nuance the artist wrote keeps its place among the others: nothing is flattened, nothing falls to silence.
		// leaning: what the rhythm of the others adds to it, in odds.
		float articulate(int track, float written, double leaning = 0.0) const;

		std::array<FeelMotion, NUM_MODULES> dials{};
		void conduct(int track, bool force, bool hardness);
		const FeelListener &listener(int track) const { return listeners[track]; }
		std::uint64_t stamp() const { return revision; } // of the last gesture, whoever hears it
		const AttackMoment &gesture() const { return listeners[ROOM].gesture(); }
		const FeelNetwork &relations() const { return network; }
		double memory() const { return response; }
		float energy() const { return input.load(std::memory_order_relaxed); }
		const PhraseTrail &trail(int track) const { return (*trails)[static_cast<std::size_t>(track)]; }
		AttackMoment trace(int track, int note) const { return trail(track).last(note); }

	private:
		void strike(int s, double at, double force);
		// In the rhythm of the song.
		void inSong(int s, double at, double beat, double force);

		void listenToHands();

		// The energies move on a grid of their own, that no block size can shift.
		void settle(std::int64_t sample);

		const Ensemble &gathered();
		bool follows(int track) const { return active && tempo > 0.0 && track < SEQ_TRACKS && hears(track); }
		// Inside the range that is being rendered: the seconds, and the quarters of the song.
		double moment() const { return now() + inside / sampleRate; }
		double here() const { return quarter + inside * tempo / sampleRate; }

		bool plays(int listener, int source) const { return source < SEQ_TRACKS && (hands[listener] >> source & 1u) != 0; }
		// One musician rests at one place, between those of his instruments.
		double restOf(int listener, unsigned with) const;

		void remember();

		// Those for whom the last finger just left.
		void unwind(unsigned before);

		// `tracks`: those the gesture plays, none for an audio input.
		void impulse(double at, float strength, double beat, unsigned tracks = 0, int key = -1);
		// How much of a stroke of that source arrives at each painted line.
		PaintWaves::Reach reachOf(int source) const;

		template <typename Action>
		void visit(unsigned tracks, Action act)
		{
			for (std::size_t t = 0; t < trails->size(); ++t)
				if (const auto mask = 1u << t; tracks & mask)
				{
					auto &row = (*trails)[t];
					act(row);
					held = row.held() ? held | mask : held & ~mask;
				}
		}

		double now() const { return static_cast<double>(samples) / sampleRate; }
		using Trails = std::array<PhraseTrail, SEQ_TRACKS>;
		const std::atomic<int> *root, *scale;
		FeelNetwork network;
		PaintWaves paint;
		bool rolling = false; // the song plays, whether anybody follows or not
		std::unique_ptr<FeelHistory> history = std::make_unique<FeelHistory>();
		std::unique_ptr<Trails> trails = std::make_unique<Trails>();
		std::unique_ptr<FeelMirror> rhythm = std::make_unique<FeelMirror>();
		Ensemble company;
		std::atomic<unsigned> listening{EVERYONE}, changed{0};
		std::atomic<bool> renew{true};
		std::atomic<double> clock{0.0}, handDelay{0.0}, inputDelay{0.0};
		std::atomic<float> input{0.0f};
		std::array<FeelSource, SOURCES> sources{}; // the hands on each track, then each audio input
		template <std::size_t N>
		static constexpr std::array<double, N> whole()
		{
			std::array<double, N> all{};
			for (auto &one : all)
				one = 1.0;
			return all;
		}
		std::array<double, SOURCES> carries = whole<SOURCES>();
		std::array<double, ROOM + 1> heeds = whole<ROOM + 1>();
		std::array<FeelSource, SEQ_TRACKS> scores{}; // what is written on each track
		std::array<unsigned, SEQ_TRACKS + 1> hands{}; // of each track, those of its musician; the room plays nothing
		std::array<FeelEnergy, SEQ_TRACKS + 1> energies{};
		std::array<double, SEQ_TRACKS + 1> rests{};
		std::array<FeelRange, SEQ_TRACKS + 1> ranges{};
		std::array<float, input::COUNT> levels{};
		std::int64_t steps = 0;
		FeelManner manner;
		std::array<FeelListener, SEQ_TRACKS + 1> listeners{};
		std::uint64_t revision = 0;
		bool active = false;
		unsigned held = 0;
		std::int64_t samples = 0;
		int inside = 0; // samples of the range that is being rendered
		int measured = 0, window = 1;
		std::array<FeelInput, input::COUNT> settings{};
		const float meterFloor = FeelInput::amplitude(feel::MIN_DB);
		std::array<std::atomic<float>, input::COUNT> meters{}, tints{};
		std::array<InputEar, input::COUNT> ears{};
		std::array<HandEar, SEQ_TRACKS> handEars{};
		std::array<float, SEQ_TRACKS> handLevels{};
		std::array<bool, SEQ_TRACKS> bySound{};
		std::array<float, input::COUNT> loudest{};
		double lastInput = -1.0, response = 1.0;
		double sampleRate = 1.0, quarter = -1.0, tempo = 0.0;
	};
}
