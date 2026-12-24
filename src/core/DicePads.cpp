// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/DicePads.h"
#include <utility>
#include "PluginProcessor.h"

namespace instrument
{
	void DicePads::stopAll()
	{
		for (auto &one : dice)
			one.turning = false;
	}

	DrawPlan DicePads::planOf(int button) const
	{
		const NoteDice notes(processor);
		return button == midibutton::DiceAll ? notes.every() : notes.one(button - midibutton::Dice);
	}

	DicePads::Turn DicePads::turnOf(int button) const
	{
		const auto &data = processor.getSequencerData();
		if (button == midibutton::DiceAll) // the whole scene
		{
			const int step = data.currentStep.load();
			return {static_cast<double>(step), step == data.grid().count() - 1, step >= 0};
		}
		const int track = button - midibutton::Dice;
		const auto id = data.shown(track);
		if (!data.hears(id))
			return {};
		if (!data.phrases.enabled(id))
		{
			const int step = data.stepOf(track);
			return {static_cast<double>(step), step == data.trackGrid(id).count() - 1, step >= 0};
		}
		const auto phrase = data.phrases.get(id);
		const double place = data.phrasePositions[static_cast<std::size_t>(track)].load();
		if (phrase == nullptr || !phrase->looping() || place < 0.0)
			return {};
		return {place, phrase->loopEnd - place <= LEAD * data.displayedTempo() / SECONDS_PER_MINUTE, true};
	}

	// Once a loop: when it nearly ends or, if that went by unseen, when it has turned.
	bool DicePads::isDue(int button)
	{
		auto &one = at(button);
		const auto now = turnOf(button);
		if (!now.plays)
		{
			one.thrown = false;
			one.last = 0.0;
			return false;
		}
		const bool turned = now.place < std::exchange(one.last, now.place), missed = turned && !one.thrown;
		if (turned && !now.ends)
			one.thrown = false;
		return missed || (now.ends && !one.thrown);
	}

	void DicePads::act(int button)
	{
		auto &one = at(button);
		const auto plan = planOf(button);
		if (plan.order().empty())
			return stop(button);
		if (!one.turning && !processor.getMidiLearnManager().buttons().triggers(button))
		{
			one.turning = true;
			one.series = ++series;
			one.last = 0.0;
		}
		NoteDice(processor).roll(plan, one.turning ? one.series : 0);
		one.thrown = turnOf(button).ends;
	}

	void DicePads::advance()
	{
		const auto &buttons = processor.getMidiLearnManager().buttons();
		for (int b = 0; b < midibutton::Arm; ++b)
		{
			if (!midibutton::isDice(b))
				continue;
			auto &one = at(b);
			one.waiting += deck.take(b).count;
			if (!buttons.isLinked(b) || buttons.triggers(b))
				stop(b);
			if ((one.waiting == 0 && !one.turning) || processor.edits().isBusy())
				continue;
			if (one.waiting > 0)
			{
				const bool turns = !buttons.triggers(b), odd = one.waiting % 2 != 0;
				one.waiting = 0;
				if (turns && one.turning && odd)
					stop(b);
				else if (!turns || odd)
					act(b);
			}
			else if (isDue(b))
				act(b);
		}
	}
}
