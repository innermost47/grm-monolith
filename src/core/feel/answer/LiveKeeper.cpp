// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/feel/answer/LiveKeeper.h"
#include <algorithm>
#include <cmath>
#include "core/sequencer/EditHistory.h"
#include "core/rolls/PhraseEdit.h"
#include "core/rolls/RollSwitch.h"

namespace instrument
{
	const LiveTurn &LiveKeeper::shown(int track)
	{
		if (!place::isModule(track))
			return none;
		const auto &turn = strokes.latest(track);
		auto &last = seen[static_cast<std::size_t>(track)];
		if (last.stamp != turn.stamp)
			last = {turn.stamp, history.sequenceVersion(), false};
		// At rest nobody plans again: a score that has changed since is another one.
		const bool old = last.kept || (!data.hears(turn.pattern) && last.revision != history.sequenceVersion());
		return old || turn.pattern != data.shown(track) ? none : turn;
	}

	bool LiveKeeper::betweenSteps(const LiveTurn &turn) const
	{
		if (turn.count == 0) // of no pattern at all, perhaps
			return false;
		const double step = data.trackGrid(turn.pattern).quarters();
		return !data.phrases.enabled(turn.pattern) && std::any_of(turn.begin(), turn.end(), [step](const LiveTurn::Note &one) { return std::abs(one.at / step - std::round(one.at / step)) > 1.0e-6; });
	}

	bool LiveKeeper::needsRoll(int track) { return betweenSteps(shown(track)); }

	void LiveKeeper::keep(unsigned tracks)
	{
		const auto kept = [tracks](int t) { return (tracks >> t & 1u) != 0; };
		bool rolls = false;
		for (int t = 0; t < NUM_MODULES; ++t)
			rolls |= kept(t) && needsRoll(t);
		history.beginSequence();
		for (int t = 0; t < NUM_MODULES; ++t)
		{
			if (!kept(t))
				continue;
			const auto turn = shown(t); // as it was before the score changes
			const bool becomesRoll = rolls && !data.phrases.enabled(data.shown(t)) && (!turn.empty() || writes(data.shown(t))); // the hands of one musician stay together
			if (becomesRoll)
				toRoll(data.shown(t));
			if (turn.empty())
				continue;
			write(turn, becomesRoll);
			seen[static_cast<std::size_t>(t)].kept = true;
		}
		history.endSequence();
		strokes.settle(tracks);
	}

	bool LiveKeeper::writes(PatternId id) const
	{
		const auto &steps = data.steps(id);
		return std::any_of(steps.begin(), steps.begin() + data.trackGrid(id).count(), [](const auto &step) { return step.gate.load(); });
	}

	void LiveKeeper::toRoll(PatternId id) const
	{
		const auto grid = data.trackGrid(id);
		const auto current = data.phrases.get(id);
		auto phrase = RollSwitch::to(RollKind::Piano, current.get(), data.steps(id), grid);
		PhraseEdit::takeSteps(phrase, PhraseEdit::notesOf(data.steps(id), grid, phrase.length)); // what is heard, not what an older roll said
		data.phrases.set(id, std::move(phrase));
	}

	void LiveKeeper::write(const LiveTurn &turn, bool everyBar) const
	{
		if (data.phrases.enabled(turn.pattern))
		{
			auto phrase = data.phrases.edit(turn.pattern);
			for (double from = 0.0; from < phrase.length; from += everyBar ? turn.loop : phrase.length)
				for (const auto &one : turn)
				{
					PhraseNote note;
					note.start = from + one.at;
					note.length = one.length;
					note.note = one.key;
					note.velocity = one.velocity;
					if (note.start < phrase.length)
						phrase.notes.push_back(note);
				}
			for (double from = 0.0; from < phrase.length; from += everyBar ? turn.loop : phrase.length)
				for (int i = 0; i < turn.accented; ++i)
				{
					const auto &one = turn.accents[static_cast<std::size_t>(i)];
					for (auto &note : phrase.notes)
						if (note.note == one.key && std::abs(note.start - from - one.at) < 1.0e-6)
							note.velocity = one.velocity;
				}
			phrase.arrange();
			phrase.diced = false; // chosen: the dice of the sequencer leave it alone
			data.phrases.set(turn.pattern, std::move(phrase));
			return;
		}
		const double step = data.trackGrid(turn.pattern).quarters();
		auto &steps = data.steps(turn.pattern);
		for (const auto &one : turn)
		{
			const double at = one.at / step;
			const auto i = static_cast<std::size_t>(std::lround(at));
			if (std::abs(at - std::round(at)) > 1.0e-6 || i >= steps.size() || steps[i].gate.load())
				continue; // a step cannot stand between two others
			steps[i].note.store(one.key);
			steps[i].velocity.store(one.velocity);
			steps[i].hold.store(false);
			steps[i].slide.store(false);
			steps[i].gate.store(true);
		}
		for (int k = 0; k < turn.accented; ++k)
		{
			const auto &one = turn.accents[static_cast<std::size_t>(k)];
			if (const auto i = static_cast<std::size_t>(std::lround(one.at / step)); i < steps.size() && steps[i].gate.load() && steps[i].note.load() == one.key)
				steps[i].velocity.store(one.velocity);
		}
	}
}
