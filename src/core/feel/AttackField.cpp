// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/feel/AttackField.h"
#include <algorithm>
#include <cmath>
#include <utility>

namespace instrument
{
	AttackField::AttackField(const std::atomic<int> *key, const std::atomic<int> *mode)
		: root(key), scale(mode)
	{
		for (int t = 0; t < ROOM; ++t)
			listeners[t].ignore(hands[t] = 1u << t);
		for (int i = 0; i < input::COUNT; ++i)
			sources[SEQ_TRACKS + i] = FeelSource(FeelSource::SOUND);
		scores.fill(FeelSource(FeelSource::SCORE));
	}

	void AttackField::listen(unsigned tracks)
	{
		const auto before = listening.exchange(tracks);
		if ((before == 0) != (tracks == 0))
			renew.store(true);
		changed.fetch_or(before ^ tracks);
	}

	void AttackField::begin(const TransportState &transport, double rate)
	{
		if (std::exchange(rolling, transport.playing) != transport.playing && rolling)
			paint.reset(); // the same song moves the same way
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

	void AttackField::reset()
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
		clock.store(0.0);
		input.store(0.0f);
	}

	void AttackField::advance(int count)
	{
		settle(samples + count);
		samples += count;
		inside = 0;
		quarter += count * tempo / sampleRate;
		clock.store(now(), std::memory_order_relaxed);
	}

	void AttackField::share(int track, unsigned with)
	{
		if (std::exchange(hands[track], with) != with)
			listeners[track].ignore(with);
	}

	void AttackField::join(int track, bool drum, double open, double answers)
	{
		company.drums = drum ? company.drums | 1u << track : company.drums & ~(1u << track);
		company.shares[track] = open;
		company.answers[track] = answers;
	}

	void AttackField::collect(int strip, const StereoOutput &sound)
	{
		const float left = static_cast<float>(sound.left), right = static_cast<float>(sound.right);
		loudest[strip] = std::max({loudest[strip], std::abs(left), std::abs(right)});
		if (enabled())
			ears[strip].collect(left, right);
	}

	void AttackField::hearSound(int track, bool sound)
	{
		if (std::exchange(bySound[track], sound) == sound)
			return;
		sources[track] = FeelSource(sound ? FeelSource::PLAYED : FeelSource::HANDS); // not on the same scale: its habits are learnt again
		handEars[track].reset();
		handLevels[track] = 0.0f;
	}

	void AttackField::change(int track)
	{
		if (bySound[track])
			sources[track].forget();
	}

	void AttackField::hear(int offset)
	{
		inside = offset;
		paint.advance(sampleRate, rolling ? tempo : 0.0);
		if (active)
			settle(samples + offset);
		for (int t = 0; t < SEQ_TRACKS && enabled(); ++t)
			if (bySound[t])
				handEars[t].collect();
		if (++measured < window)
			return;
		measured = 0;
		HeardMoment heard;
		PaintWaves::Reach shaken{};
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
			{
				strike(SEQ_TRACKS + i, now() + offset / sampleRate, one.stroke);
				const auto reach = reachOf(SEQ_TRACKS + i);
				for (std::size_t t = 0; t < reach.size(); ++t)
					shaken[t] = std::max(shaken[t], one.stroke * reach[t]);
			}
			else if (one.growth > 0.0f)
			{
				rhythm->grow(SEQ_TRACKS + i, one.growth);
				sources[SEQ_TRACKS + i].grow(one.growth);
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
			paint.feed(shaken, 1.0);
			lastInput = at;
		}
		else if (heard.growth > 0.0f)
			for (auto &listener : listeners)
				listener.grow(lastInput, heard.growth);
		input.store(heard.level, std::memory_order_relaxed);
	}

	void AttackField::touch(int note, float strength, unsigned tracks, bool midi, bool pitched)
	{
		if (!rolling || !tracks || note < MIDI_NOTE_MIN || note > MIDI_NOTE_MAX)
			return;
		if (strength > 0.0f)
		{
			PaintWaves::Reach reach{};
			for (int s = 0; s < SEQ_TRACKS; ++s)
				if ((tracks >> s & 1u) != 0)
				{
					const auto its = reachOf(s);
					for (std::size_t t = 0; t < reach.size(); ++t)
						reach[t] = std::max(reach[t], its[t]);
				}
			paint.feed(reach, strength);
		}
		if (!active)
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

	void AttackField::pedal(unsigned tracks, bool down, bool all)
	{
		const auto before = held;
		network.pedal(tracks, down, all, now());
		visit(tracks, [&](PhraseTrail &row) { row.pedal(down, now(), all); });
		if (!all)
			unwind(before);
	}

	PaintWaves::Reach AttackField::reachOf(int source) const
	{
		PaintWaves::Reach reach{};
		for (int t = 0; t < SEQ_TRACKS; ++t)
			reach[t] = t == source ? 1.0 : hears(t) && !plays(t, source) ? carries[source] * heeds[t] : 0.0;
		return reach;
	}

	void AttackField::accent(int track, float strength, bool melody)
	{
		if (!rolling || strength <= 0.0f)
			return;
		paint.feed(reachOf(track), strength);
		if (!active)
			return;
		for (int t = 0; melody && t < SEQ_TRACKS; ++t)
			if (!plays(t, track))
				listeners[t].accompany(quarter, strength);
		scores[track].stroke(now(), strength, true);
		rhythm->strike(FeelMirror::HANDS + track, moment(), here(), strength);
	}

	void AttackField::sounded()
	{
		if (active)
			rhythm->sounded(moment());
	}

	void AttackField::turnBar(double at)
	{
		if (active && tempo > 0.0)
			rhythm->turn(at, 1.0 / tempo, gathered());
	}

	void AttackField::delayed(double byHand, double throughInput)
	{
		handDelay.store(byHand);
		inputDelay.store(throughInput);
	}

	Pocket AttackField::pocket(int track, const SequencerGrid &grid, double barOrigin) const
	{
		if (tempo <= 0.0 || !hears(track))
			return {};
		const bool known = handDelay.load(std::memory_order_relaxed) > 0.0;
		return PocketEar::listen(listeners[track].heard(), grid, barOrigin, quarter, 1.0 / tempo, known ? timing::KNOWN_DOUBT : timing::UNKNOWN_DOUBT);
	}

	double AttackField::crowd(int track) const
	{
		int live = 0, written = 0;
		listeners[track].heard().between(quarter - 1.0, quarter, [&live](const FigureStroke &) { ++live; });
		listeners[track].written().between(quarter - 1.0, quarter, [&written](const FigureStroke &) { ++written; });
		return std::min(1.0, std::max(live, written) / roll::BUSY);
	}

	float AttackField::articulate(int track, float written, double leaning) const
	{
		if (leaning <= FeelMirror::SILENT)
			return 0.0f;
		const double carried = lift(track), moved = (std::abs(carried) < feel::STILL ? 0.0 : carried) + leaning;
		return written <= 0.0f || moved == 0.0 ? written : static_cast<float>(FeelSource::effort(FeelSource::odds(written) + moved));
	}

	void AttackField::conduct(int track, bool force, bool hardness)
	{
		const double pull = feel::DIAL * std::tanh(lift(track));
		dials[track].aim(force ? pull : 0.0, hardness ? pull : 0.0);
	}

	void AttackField::strike(int s, double at, double force)
	{
		sources[s].stroke(at, force, manner.learns);
		inSong(s, at, here(), force);
	}

	void AttackField::inSong(int s, double at, double beat, double force)
	{
		const double late = (s < SEQ_TRACKS ? handDelay : inputDelay).load(std::memory_order_relaxed) * tempo; // he played with what he was hearing
		rhythm->strike(s, at, std::max(0.0, beat - late), static_cast<float>(force));
	}

	void AttackField::listenToHands()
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
				sources[t].grow(one.growth);
		}
	}

	void AttackField::settle(std::int64_t sample)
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
				FeelEnergy::Call live, score;
				for (int s = 0; s < SOURCES; ++s)
					if (!plays(t, s))
						live.add(carries[s] * sources[s].push(), sources[s].presence(), sources[s].insists());
				for (int s = 0; s < SEQ_TRACKS; ++s)
					if (!plays(t, s))
						score.add(carries[s] * scores[s].push(), scores[s].presence(), scores[s].insists());
				// Two instruments of one musician hear the same, and go together unless their own share says otherwise.
				live.sum *= heeds[t];
				score.sum *= heeds[t];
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

	const Ensemble &AttackField::gathered()
	{
		company.hands = hands;
		company.listening = listening.load(std::memory_order_relaxed);
		return company;
	}

	double AttackField::restOf(int listener, unsigned with) const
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

	void AttackField::remember()
	{
		FeelHistory::Moment moment;
		const auto level = [](double push) { return static_cast<float>(0.5 + 0.5 * std::tanh(push / feel::LIFT)); };
		for (int s = 0; s < SOURCES; ++s)
		{
			moment.written[s] = s < SEQ_TRACKS && sources[s].presence() < feel::FAINT && scores[s].presence() > 0.0;
			const auto &heard = moment.written[s] ? scores[s] : sources[s];
			moment.push[s] = level(carries[s] * heard.push());
			moment.presence[s] = static_cast<float>(heard.presence());
		}
		for (int t = 0; t <= ROOM; ++t)
		{
			moment.energy[t] = static_cast<float>(energies[t].level());
			moment.reserve[t] = static_cast<float>(energies[t].reserve());
		}
		history->write(moment);
	}

	void AttackField::unwind(unsigned before)
	{
		for (int t = 0; t <= ROOM; ++t)
		{
			auto &listener = listeners[t];
			if (listener.holds(before) && !listener.holds(held) && listener.unwind(now(), response))
				++revision;
		}
	}

	void AttackField::impulse(double at, float strength, double beat, unsigned tracks, int key)
	{
		++revision;
		// He played with what he was hearing: that is where he meant it.
		const double late = (tracks == 0 ? inputDelay : handDelay).load(std::memory_order_relaxed) * tempo, meant = beat < 0.0 ? beat : std::max(0.0, beat - late);
		for (int t = 0; t <= ROOM; ++t)
			if (listeners[t].hears(tracks))
				listeners[t].strike(at, strength, beat, tracks, key, meant);
	}
}
