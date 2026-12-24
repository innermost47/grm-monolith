// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/StepTake.h"
#include <algorithm>
#include <cmath>
#include <utility>
#include "core/PatternBank.h"

namespace instrument
{
	namespace
	{
		int within(int key) // by octaves
		{
			while (key < SEQ_NOTE_MIN)
				key += OCTAVE_SEMITONES;
			while (key > SEQ_NOTE_MAX)
				key -= OCTAVE_SEMITONES;
			return key;
		}
	}

	void StepTake::add(const PhraseTouch &touch, const TakeRules &rules, SequencerData &data)
	{
		const double quarters = data.trackGrid(pattern).quarters();
		for (auto &note : notes)
		{
			if (!note.held || note.key != touch.note)
				continue;
			note.held = false; // let go, or struck again
			note.hold = !rules.strokes && touch.song - note.song > HOLDS * quarters;
			if (note.written && note.hold)
				write(note, data);
		}
		if (touch.value > 0.0f)
			press(touch, rules, data);
		notes.erase(std::remove_if(notes.begin(), notes.end(), [](const Note &note) { return note.written && !note.held; }), notes.end());
	}

	void StepTake::press(const PhraseTouch &touch, const TakeRules &rules, SequencerData &data)
	{
		const auto grid = data.trackGrid(pattern);
		const auto turn = std::max(0ll, std::llround(touch.song / grid.quarters())); // steps, since the song began
		const int step = static_cast<int>(turn % grid.count()), perBar = std::max(1, static_cast<int>(std::lround(rules.bar / grid.quarters()))), bar = step / perBar;
		if (rules.rewrites && turns.enters(bar, static_cast<double>(turn - step % perBar) * grid.quarters()))
		{
			for (int s = bar * perBar; s < std::min((bar + 1) * perBar, grid.count()); ++s)
			{
				auto blank = PatternBank::read(std::as_const(data).steps(pattern)[static_cast<std::size_t>(s)]);
				blank.gate = blank.hold = blank.slide = false;
				change(s, blank, data);
			}
			for (auto &note : notes) // played in the turn before, not written yet
				note.written |= note.step / perBar == bar;
		}
		notes.push_back({step, touch.note, within(touch.note), touch.value, touch.song});
	}

	void StepTake::follow(int playhead, SequencerData &data)
	{
		const int count = data.trackGrid(pattern).count();
		for (auto &note : notes)
			if (!note.written && (playhead < 0 || 2 * (((playhead - note.step) % count + count) % count) < count))
				write(note, data);
		notes.erase(std::remove_if(notes.begin(), notes.end(), [](const Note &note) { return note.written && !note.held; }), notes.end());
	}

	void StepTake::write(Note &note, SequencerData &data)
	{
		auto values = PatternBank::read(std::as_const(data).steps(pattern)[static_cast<std::size_t>(note.step)]);
		if (note.written && (!values.gate || values.note != note.note)) // another one took its step meanwhile
			return;
		note.written = true;
		values.gate = true;
		values.slide = false;
		values.hold = note.hold;
		values.note = note.note;
		values.velocity = note.velocity;
		values.strikeZone = values.hardness = StepValues{}.strikeZone; // as the knobs of the module say, like the key that was played
		change(note.step, values, data);
	}

	void StepTake::change(int step, const StepValues &values, SequencerData &data)
	{
		auto &state = data.steps(pattern)[static_cast<std::size_t>(step)];
		before.try_emplace(step, PatternBank::read(state));
		PatternBank::write(values, state);
	}

	std::map<int, StepValues> StepTake::finish(SequencerData &data)
	{
		for (auto &note : notes)
			if (!note.written)
				write(note, data);
		notes.clear();
		turns.clear();
		std::map<int, StepValues> taken;
		for (const auto &[step, was] : std::exchange(before, {}))
		{
			auto &state = data.steps(pattern)[static_cast<std::size_t>(step)];
			if (const auto now = PatternBank::read(state); !(now == was))
				taken.emplace(step, now);
			PatternBank::write(was, state);
		}
		return taken;
	}
}
