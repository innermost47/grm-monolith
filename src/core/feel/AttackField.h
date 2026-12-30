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
	// Written attacks give context, move a painted wave, and lead the energy when nobody plays. Only live gestures lead the harmony.
	class AttackField
	{
	public:
		static constexpr int ROOM = SEQ_TRACKS; // has no part of its own: it hears everybody
		static constexpr int SOURCES = SEQ_TRACKS + input::COUNT;
		static constexpr unsigned EVERYONE = (1u << SEQ_TRACKS) - 1u;
		explicit AttackField(const std::atomic<int> *key = nullptr, const std::atomic<int> *mode = nullptr)
			: root(key), scale(mode)
		{
			for (int t = 0; t < ROOM; ++t)
				listeners[t].ignore(hands[t] = 1u << t);
			for (int i = 0; i < input::COUNT; ++i)
				sources[SEQ_TRACKS + i] = FeelSource(FeelSource::SOUND);
			scores.fill(FeelSource(FeelSource::SCORE));
		}
		bool enabled() const { return listening.load() != 0; }
		bool hears(int track) const { return track == ROOM ? enabled() : (listening.load() >> track & 1u) != 0; }
		// The tracks that listen, one bit each. One that joins or leaves starts afresh, the others go on.
		void listen(unsigned tracks)
		{
			const auto before = listening.exchange(tracks);
			if ((before == 0) != (tracks == 0))
				renew.store(true);
			changed.fetch_or(before ^ tracks);
		}

		void begin(const TransportState &transport, double rate)
		{
			const bool playing = transport.playing && enabled();
			if (renew.exchange(false) || (active && !playing))
				reset();
			if (const auto moved = changed.exchange(0))
				for (int t = 0; t < SEQ_TRACKS; ++t)
					if ((moved >> t & 1u) != 0)
					{
						listeners[t].reset();
						network.forget(t);
						rhythm->forget(t);
						energies[t].reset(rests[t]);
						if (t < static_cast<int>(dials.size())) // an audio input has no knobs of force
							dials[t].clear();
					}
			if (playing && !active)
			{
				history->clear(); // the last Play stays in sight until the next one
				samples = measured = steps = 0; // its time starts with the song: nothing to catch up, and the same song gives the same strokes
				phase = 0.0;
			}
			if (playing)
				rhythm->begin(transport, active ? quarter : -1.0);
			active = playing;
			sampleRate = rate;
			for (auto &ear : ears)
				ear.prepare(rate);
			for (auto &ear : handEars)
				ear.prepare(rate);
			quarter = transport.playing ? transport.ppq : -1.0;
			tempo = transport.playing ? transport.bpm / SECONDS_PER_MINUTE : 0.0;
			response = std::clamp(feel::RESPONSE_BEATS / (tempo > 0.0 ? tempo : 2.0), feel::MIN_RESPONSE, feel::MAX_RESPONSE);
			window = std::max(1, static_cast<int>(std::lround(sampleRate * feel::INPUT_WINDOW)));
		}

		void reset()
		{
			for (auto &dial : dials)
				dial.clear();
			network.reset();
			++revision;
			for (auto &listener : listeners)
				listener.reset();
			for (auto &row : *trails)
				row.clear();
			rhythm->reset();
			for (auto &source : sources)
				source.rest();
			for (auto &score : scores)
				score.rest();
			for (int t = 0; t <= ROOM; ++t)
				energies[t].reset(rests[t]);
			held = 0;
			samples = measured = steps = 0;
			levels.fill(0.0f);
			for (auto &ear : ears)
				ear.reset();
			for (auto &ear : handEars)
				ear.reset();
			handLevels.fill(0.0f);
			for (auto &meter : meters)
				meter.store(0.0f, std::memory_order_relaxed);
			for (auto &tint : tints)
				tint.store(0.0f, std::memory_order_relaxed);
			lastInput = -1.0;
			phase = 0.0;
			clock.store(0.0);
			input.store(0.0f);
		}

		void advance(int count)
		{
			settle(samples + count);
			samples += count;
			inside = 0;
			quarter += count * tempo / sampleRate;
			clock.store(now(), std::memory_order_relaxed);
		}

		// The tracks that one musician plays with this one, itself included: he hears none of them, and has one energy.
		void share(int track, unsigned with)
		{
			if (std::exchange(hands[track], with) != with)
				listeners[track].ignore(with);
		}
		// drum: it is a percussion. open: how much of the rhythm of the others it lets into its own, 1 as a natural musician (FeelMirror).
		void join(int track, bool drum, double open)
		{
			company.drums = drum ? company.drums | 1u << track : company.drums & ~(1u << track);
			company.shares[track] = open;
		}
		void behave(const FeelManner &how) { manner = how; }
		void stretch(int track, const FeelRange &range) { ranges[track] = range; }
		// Where the strokes of a track settle when nobody leads: 0 as written, or beside a drone.
		void settleAt(int track, double odds) { rests[track] = odds; }

		void calibrate(int strip, FeelInput setting) { settings[strip] = setting; }
		float meter(int strip) const { return meters[strip].load(std::memory_order_relaxed); }
		// From the darkest (-1) to the brightest (1) this input has been.
		float colour(int strip) const { return tints[strip].load(std::memory_order_relaxed); }
		void collect(int strip, const StereoOutput &sound)
		{
			const float left = static_cast<float>(sound.left), right = static_cast<float>(sound.right);
			loudest[strip] = std::max({loudest[strip], std::abs(left), std::abs(right)});
			if (enabled())
				ears[strip].collect(left, right);
		}

		// Whether what the hands play on a track is heard by its sound (collectHands), or only by the force of the keys: a sound that is
		// not theirs alone would make the accompanists listen to themselves.
		void hearSound(int track, bool sound)
		{
			if (std::exchange(bySound[track], sound) == sound)
				return;
			sources[track] = FeelSource(sound ? FeelSource::PLAYED : FeelSource::HANDS); // not on the same scale: its habits are learnt again
			handEars[track].reset();
			handLevels[track] = 0.0f;
		}
		// Another instrument sits there: how loud it is, is to be learnt.
		void change(int track)
		{
			if (bySound[track])
				sources[track].forget();
		}
		bool hearsSound(int track) const { return bySound[track]; }
		void collectHands(int track, double left, double right) { handEars[track].add(left, right); }

		// Keep measuring while stopped. Only a physical rise can start a gesture,
		// so turning up sensitivity on a held note cannot retrigger it.
		void hear(int offset)
		{
			inside = offset;
			if (active)
				phase += feel::WAVE_RATE;
			if (phase >= sampleRate)
			{
				phase -= sampleRate;
				network.travel(response);
			}
			if (active)
				settle(samples + offset);
			for (int t = 0; t < SEQ_TRACKS && enabled(); ++t)
				if (bySound[t])
					handEars[t].collect();
			if (++measured < window)
				return;
			measured = 0;
			HeardMoment heard;
			for (int i = 0; i < input::COUNT; ++i)
			{
				const float peak = std::exchange(loudest[i], 0.0f);
				const float heldPeak = meter(i) * feel::METER_DECAY;
				meters[i].store(std::max(peak, heldPeak < meterFloor ? 0.0f : heldPeak), std::memory_order_relaxed);
				if (!enabled())
					continue;
				// Listening while stopped too: a string already ringing at Play is no new stroke.
				const auto one = ears[i].measure(settings[i]);
				tints[i].store(one.colour, std::memory_order_relaxed);
				if (!active)
					continue;
				levels[i] = one.level;
				rhythm->sound(i, moment(), peak, feel::INPUT_WINDOW);
				if (one.stroke > 0.0f)
					strike(SEQ_TRACKS + i, now() + offset / sampleRate, one.stroke);
				else if (one.growth > 0.0f)
				{
					rhythm->grow(SEQ_TRACKS + i, one.growth);
					sources[SEQ_TRACKS + i].grow(one.growth);
					carry(SEQ_TRACKS + i);
				}
				heard.level = std::max(heard.level, one.level);
				heard.stroke = std::max(heard.stroke, one.stroke);
				heard.growth = std::max(heard.growth, one.growth);
			}
			listenToHands();
			if (!active)
				return;
			const double at = now() + offset / sampleRate;
			if (heard.stroke > 0.0f && at - lastInput > feel::INPUT_REST)
			{
				impulse(at, heard.stroke, quarter + offset * tempo / sampleRate);
				lastInput = at;
			}
			else if (heard.growth > 0.0f)
				for (auto &listener : listeners)
					listener.grow(lastInput, heard.growth);
			input.store(heard.level, std::memory_order_relaxed);
		}

		void touch(int note, float strength, unsigned tracks, bool midi, bool pitched = true)
		{
			if (!active || !tracks || note < MIDI_NOTE_MIN || note > MIDI_NOTE_MAX)
				return;
			if (strength > 0.0f)
			{
				impulse(now(), strength, quarter, tracks, pitched ? note : -1);
				for (int t = 0; t < SEQ_TRACKS; ++t)
					if ((tracks >> t & 1u) != 0)
					{
						if (bySound[t])
							handEars[t].press(now(), quarter, strength);
						else
							strike(t, now(), strength);
					}
				if (pitched)
					network.excite(note, strength, now(), tracks);
			}
			if (midi)
			{
				const auto before = held;
				network.hold(note, tracks, pitched && strength > 0.0f, now());
				visit(tracks, [&](PhraseTrail &row)
				{
					if (strength > 0.0f)
						row.press({now(), -1.0, quarter, strength, note});
					else
						row.lift(note, now());
				});
				unwind(before);
			}
		}

		void pedal(unsigned tracks, bool down, bool all = false)
		{
			const auto before = held;
			network.pedal(tracks, down, all, now());
			visit(tracks, [&](PhraseTrail &row) { row.pedal(down, now(), all); });
			if (!all)
				unwind(before);
		}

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
		double motion(double fraction, int track = ROOM) const
		{
			return hears(track) ? network.membrane(track).motion(track, fraction) : 0.0;
		}

		// A written attack, as it was written: it moves the others, whether its own track listens or not.
		void accent(int track, float strength, bool melody = false)
		{
			if (!active || strength <= 0.0f)
				return;
			for (int t = 0; melody && t < SEQ_TRACKS; ++t)
				if (!plays(t, track))
					listeners[t].accompany(quarter, strength);
			network.accent(track, hands[track], strength);
			scores[track].stroke(now(), strength, true);
			rhythm->strike(FeelMirror::HANDS + track, moment(), here(), strength);
		}
		// A track or Feel has made a module sound: a microphone may hear it.
		void sounded()
		{
			if (active)
				rhythm->sounded(moment());
		}

		// The rhythm of the others, for the hands that play the tracks (LiveStrokes). Quarters of the song, that may be a little ahead.
		double untilBar(double at) const { return rhythm->untilBar(at); }
		void turnBar(double at)
		{
			if (active && tempo > 0.0)
				rhythm->turn(at, 1.0 / tempo, gathered());
		}
		Pulse pulse(int track, double at) const { return follows(track) ? rhythm->pulse(track, at, 1.0 / tempo, company) : Pulse{}; }
		double later(int track, const Pulse &pulse) const { return follows(track) ? rhythm->later(track, pulse, company) : 0.0; }
		bool letsRoll(int track, const Pulse &pulse) const { return !follows(track) || rhythm->letsRoll(track, pulse, company); }
		bool quiet(int track, double at) const { return follows(track) && rhythm->quiet(track, at, company); }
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
		void delayed(double byHand, double throughInput)
		{
			handDelay.store(byHand);
			inputDelay.store(throughInput);
		}
		// Where those that a track hears put their strokes against the grid. barOrigin: quarters.
		Pocket pocket(int track, const SequencerGrid &grid, double barOrigin) const
		{
			if (tempo <= 0.0 || !hears(track))
				return {};
			const bool known = handDelay.load(std::memory_order_relaxed) > 0.0;
			return PocketEar::listen(listeners[track].heard(), grid, barOrigin, quarter, 1.0 / tempo, known ? timing::KNOWN_DOUBT : timing::UNKNOWN_DOUBT);
		}
		// How much of the last beat the others fill: 0 they leave room, 1 they are everywhere.
		double crowd(int track) const
		{
			int live = 0, written = 0;
			listeners[track].heard().between(quarter - 1.0, quarter, [&live](const FigureStroke &) { ++live; });
			listeners[track].written().between(quarter - 1.0, quarter, [&written](const FigureStroke &) { ++written; });
			return std::min(1.0, std::max(live, written) / roll::BUSY);
		}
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
		float articulate(int track, float written, double leaning = 0.0) const
		{
			if (leaning <= FeelMirror::SILENT)
				return 0.0f;
			const double carried = lift(track), moved = (std::abs(carried) < feel::STILL ? 0.0 : carried) + leaning;
			return written <= 0.0f || moved == 0.0 ? written : static_cast<float>(FeelSource::effort(FeelSource::odds(written) + moved));
		}

		std::array<FeelMotion, NUM_MODULES> dials{};
		void conduct(int track, bool force, bool hardness)
		{
			const double pull = feel::DIAL * std::tanh(lift(track));
			dials[track].aim(force ? pull : 0.0, hardness ? pull : 0.0);
		}
		const FeelListener &listener(int track) const { return listeners[track]; }
		std::uint64_t stamp() const { return revision; } // of the last gesture, whoever hears it
		const AttackMoment &gesture() const { return listeners[ROOM].gesture(); }
		const FeelNetwork &relations() const { return network; }
		double memory() const { return response; }
		float energy() const { return input.load(std::memory_order_relaxed); }
		const PhraseTrail &trail(int track) const { return (*trails)[static_cast<std::size_t>(track)]; }
		AttackMoment trace(int track, int note) const { return trail(track).last(note); }

	private:
		void strike(int s, double at, double force)
		{
			sources[s].stroke(at, force, manner.learns);
			inSong(s, at, here(), force);
		}
		// In the rhythm of the song.
		void inSong(int s, double at, double beat, double force)
		{
			const double late = (s < SEQ_TRACKS ? handDelay : inputDelay).load(std::memory_order_relaxed) * tempo; // he played with what he was hearing
			rhythm->strike(s, at, std::max(0.0, beat - late), static_cast<float>(force));
			carry(s);
		}

		void listenToHands()
		{
			for (int t = 0; t < SEQ_TRACKS && enabled(); ++t)
			{
				if (!bySound[t])
					continue;
				const auto one = handEars[t].measure();
				if (!active)
					continue;
				handLevels[t] = one.level;
				if (one.stroke > 0.0f || one.drowned)
				{
					// The sound says his energy, the key the accents of his rhythm: a high note is not an accent.
					sources[t].played(one.at, one.stroke, one.key, manner.learns);
					inSong(t, one.at, one.quarter, one.key);
				}
				else if (one.growth > 0.0f)
				{
					sources[t].grow(one.growth);
					carry(t);
				}
			}
		}

		// A frank accent takes the others along at once.
		void carry(int s)
		{
			if (sources[s].standsOut(feel::ACCENT))
				for (int t = 0; t <= ROOM; ++t)
					if (!plays(t, s))
						energies[t].accent(sources[s].accent());
		}

		// The energies move on a grid of their own, that no block size can shift.
		void settle(std::int64_t sample)
		{
			if (!active)
				return;
			constexpr double dt = 1.0 / feel::ENERGY_RATE;
			const auto &them = gathered();
			for (; static_cast<double>(steps + 1) * sampleRate <= static_cast<double>(sample) * feel::ENERGY_RATE; ++steps)
			{
				for (int s = 0; s < SOURCES; ++s)
					sources[s].step(dt, s < SEQ_TRACKS && (held >> s & 1u) != 0, s < SEQ_TRACKS ? handLevels[s] : levels[s - SEQ_TRACKS], manner.learns);
				for (auto &score : scores)
					score.step(dt, false, 0.0, true);
				for (int t = 0; t <= ROOM; ++t)
				{
					const unsigned with = hands[t] & listening.load(std::memory_order_relaxed);
					if (t < ROOM && (with & ((1u << t) - 1u)) != 0)
					{
						energies[t] = energies[firstOf(with)]; // the same musician
						continue;
					}
					FeelEnergy::Call live, score;
					for (int s = 0; s < SOURCES; ++s)
						if (!plays(t, s))
							live.add(sources[s].push(), sources[s].presence(), sources[s].insists());
					for (int s = 0; s < SEQ_TRACKS; ++s)
						if (!plays(t, s))
							score.add(scores[s].push(), scores[s].presence(), scores[s].insists());
					energies[t].step(dt, live, score, restOf(t, with), manner);
				}
				for (int t = 0; t < SEQ_TRACKS; ++t)
					company.energy[t] = energies[t].odds();
				if (tempo > 0.0)
				{
					const double at = static_cast<double>(steps + 1) * dt;
					rhythm->step(dt, at, quarter + (at - now()) * tempo, 1.0 / tempo, held, them);
				}
				if (steps % (feel::ENERGY_RATE / FeelHistory::RATE) == 0)
					remember();
			}
		}

		const Ensemble &gathered()
		{
			company.hands = hands;
			company.listening = listening.load(std::memory_order_relaxed);
			return company;
		}
		bool follows(int track) const { return active && tempo > 0.0 && track < SEQ_TRACKS && hears(track); }
		// Inside the range that is being rendered: the seconds, and the quarters of the song.
		double moment() const { return now() + inside / sampleRate; }
		double here() const { return quarter + inside * tempo / sampleRate; }

		bool plays(int listener, int source) const { return source < SEQ_TRACKS && (hands[listener] >> source & 1u) != 0; }
		static int firstOf(unsigned tracks)
		{
			int first = 0;
			while ((tracks >> first & 1u) == 0)
				++first;
			return first;
		}
		// One musician rests at one place, between those of his instruments.
		double restOf(int listener, unsigned with) const
		{
			double sum = 0.0;
			int count = 0;
			for (int t = 0; t < SEQ_TRACKS; ++t)
				if ((with >> t & 1u) != 0)
				{
					sum += ranges[t].restingAt(rests[t]);
					++count;
				}
			return count > 0 ? sum / count : ranges[listener].restingAt(rests[listener]);
		}

		void remember()
		{
			FeelHistory::Moment moment;
			const auto level = [](double push) { return static_cast<float>(0.5 + 0.5 * std::tanh(push / feel::LIFT)); };
			for (int s = 0; s < SOURCES; ++s)
			{
				moment.written[s] = s < SEQ_TRACKS && sources[s].presence() < feel::FAINT && scores[s].presence() > 0.0;
				const auto &heard = moment.written[s] ? scores[s] : sources[s];
				moment.push[s] = level(heard.push());
				moment.presence[s] = static_cast<float>(heard.presence());
			}
			for (int t = 0; t <= ROOM; ++t)
			{
				moment.energy[t] = static_cast<float>(energies[t].level());
				moment.reserve[t] = static_cast<float>(energies[t].reserve());
			}
			history->write(moment);
		}

		// Those for whom the last finger just left.
		void unwind(unsigned before)
		{
			for (int t = 0; t <= ROOM; ++t)
			{
				auto &listener = listeners[t];
				if (!listener.holds(before) || listener.holds(held) || !listener.unwind(now(), response))
					continue;
				++revision;
				if (network.membrane(t).curve(SEQ_TRACKS).slope <= 0.0)
					network.impulse(t, listener.gesture().strength, listener.gesture().key, true);
			}
		}

		// `tracks`: those the gesture plays, none for an audio input.
		void impulse(double at, float strength, double beat, unsigned tracks = 0, int key = -1)
		{
			++revision;
			// He played with what he was hearing: that is where he meant it.
			const double late = (tracks == 0 ? inputDelay : handDelay).load(std::memory_order_relaxed) * tempo, meant = beat < 0.0 ? beat : std::max(0.0, beat - late);
			for (int t = 0; t <= ROOM; ++t)
				if (listeners[t].hears(tracks))
				{
					network.impulse(t, strength, key);
					listeners[t].strike(at, strength, beat, tracks, key, meant);
				}
		}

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
		std::unique_ptr<FeelHistory> history = std::make_unique<FeelHistory>();
		std::unique_ptr<Trails> trails = std::make_unique<Trails>();
		std::unique_ptr<FeelMirror> rhythm = std::make_unique<FeelMirror>();
		Ensemble company;
		std::atomic<unsigned> listening{EVERYONE}, changed{0};
		std::atomic<bool> renew{true};
		std::atomic<double> clock{0.0}, handDelay{0.0}, inputDelay{0.0};
		std::atomic<float> input{0.0f};
		std::array<FeelSource, SOURCES> sources{}; // the hands on each track, then each audio input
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
		double phase = 0.0;
		double sampleRate = 1.0, quarter = -1.0, tempo = 0.0;
	};
}
