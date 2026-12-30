// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/feel/answer/FeelReplies.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>
#include "core/drums/Drums.h"
#include "core/engine/Engine.h"
#include "core/feel/AttackField.h"
#include "core/tuning/MusicalScales.h"
#include "models/sequencer/SequencerData.h"

namespace instrument
{
	void FeelReplies::listen(AttackField &field, const SequencerData *session)
	{
		feel = &field;
		score = session;
	}

	void FeelReplies::reset()
	{
		replies.fill({});
		responding = false;
	}

	bool FeelReplies::due() const { return score != nullptr && (responding || observed != feel->stamp()); }

	void FeelReplies::checkParts()
	{
		if (score && responding)
			for (int t = 0; t < SEQ_TRACKS; ++t)
				if (replies[t].key >= 0 && (!feel->performing() || !parts.canAnswer(t)))
					finish(t);
	}

	void FeelReplies::rest(unsigned modules)
	{
		for (int t = 0; t < SEQ_TRACKS; ++t)
			if (const auto &heard = feel->listener(t); (heard.players() & modules) != 0)
			{
				answered[t] = heard.stamp();
				finish(t);
			}
	}

	void FeelReplies::finish(int t)
	{
		lift(t);
		replies[t] = {};
	}

	void FeelReplies::lift(int t)
	{
		auto &reply = replies[t];
		if (reply.key >= 0)
			engine.endAnswer(t, reply.key);
		reply.key = -1;
		reply.sustain = false;
	}

	void FeelReplies::answer(int t)
	{
		const auto &heard = feel->listener(t);
		const auto &hand = heard.gesture();
		if (!feel->performing() || hand.start < 0.0 || (heard.players() & (1u << t)) != 0 || !parts.canAnswer(t))
			return finish(t);
		auto &r = replies[t];
		// A lift releases the sustained gesture. It is not a new onset.
		if (heard.resolving())
		{
			r.sustain = false;
			return;
		}
		const int tonic = score->keyRoot.load();
		const auto &mode = MusicalScales::all()[static_cast<std::size_t>(score->keyScale.load())];
		const auto &net = feel->relations();
		const int lead = hand.key >= 0 ? hand.key : feel::MIDDLE + tonic;
		// Fingers of a real chord rarely land on the same sample.
		const auto chord = heard.harmony() | net.heldChord(1u << t);
		unsigned occupied = 1u << (lead % OCTAVE_SEMITONES);
		for (int u = 0; u < t; ++u)
			if (replies[u].key >= 0 && !(place::isModule(u) && Drums::playsStrokes(model.modules[u])))
				occupied |= 1u << (replies[u].key % OCTAVE_SEMITONES);
		const double memory = feel->memory(), since = hand.start - r.last;
		if (r.last < 0.0 || since < 0.0)
			r.effort = 0.0;
		else
			r.effort *= std::exp(-since / memory);
		r.last = hand.start;
		const double load = r.effort / (1.0 + r.effort);
		const bool drum = place::isModule(t) && Drums::playsStrokes(model.modules[t]);
		const int rest = drum ? FIRST_PAD_KEY : SEQ_DEFAULT_NOTES[t] + static_cast<int>(std::lround((lead - feel::MIDDLE) * net.yield()));
		const int centre = r.previous < 0 ? rest : static_cast<int>(std::lround(rest + load * (r.previous - rest)));
		// Changing a sounding voice costs energy. A common tone can win
		// across different chords, while a dissonance can still resolve.
		double best = std::numeric_limits<double>::infinity();
		int note = -1;
		for (int k = SEQ_NOTE_MIN; k <= SEQ_NOTE_MAX; ++k)
		{
			if (!parts.sings(t, k) || (drum ? !Drums::answers(model.modules[t], k) : !mode.has(k - tonic)))
				continue;
			const double inertia = r.key < 0 || r.key == k ? 0.0 : net.yield() + load;
			const double energy = drum ? std::abs(k - centre) : net.relation(k, lead, centre, occupied, chord) + inertia;
			if (energy < best)
			{
				best = energy;
				note = k;
			}
		}
		if (note < 0)
			return;
		const double distance = drum ? 0.0 : std::abs(note - lead) / static_cast<double>(OCTAVE_SEMITONES);
		const double travel = net.yield() * (1.0 + distance + load) / (1.0 + hand.strength + distance);
		const double span = sampleRate * memory * net.releaseShare();
		const double projection = 1.0 / (1.0 + net.yield() * distance * distance);
		const double drive = projection * hand.strength * (1.0 - travel) - load * travel;
		const int length = std::max(1, static_cast<int>(std::lround(span * (1.0 - travel))));
		if (!drum && r.key == note)
		{
			r.sustain = feel->sustaining(t);
			r.remaining = std::max(length, r.remaining);
			return;
		}
		r.sustain = false;
		if (drive <= 0.0)
			return;
		// The attack shares the input timestamp. The wave colours it
		// without imposing a second clock or waiting for the next peak.
		if (r.key >= 0)
			lift(t);
		feel->sounded();
		const float strength = static_cast<float>(drive * std::sqrt(feel->drive(t)));
		r.previous = r.key = note;
		r.effort += strength * strength;
		r.remaining = length;
		r.sustain = !drum && feel->sustaining(t);
		engine.answer(t, note, strength);
	}

	bool FeelReplies::play()
	{
		const bool moved = std::exchange(observed, feel->stamp()) != feel->stamp();
		if (moved)
			for (int t = 0; t < SEQ_TRACKS; ++t)
				if (const auto now = feel->listener(t).stamp(); std::exchange(answered[t], now) != now)
					answer(t);
		responding = false;
		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			auto &r = replies[t];
			if (r.key < 0)
				continue;
			if (!(r.sustain && feel->sustaining(t)) && --r.remaining <= 0)
				lift(t);
			else
				responding = true;
		}
		return moved;
	}
}
