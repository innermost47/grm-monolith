// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/dice/DicePads.h"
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

	LoopTurn DicePads::turnOf(int button) const
	{
		const auto &data = processor.getSequencerData();
		return button == midibutton::DiceAll ? LoopWatch::ofScene(data) : LoopWatch::ofTrack(data, button - midibutton::Dice);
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
			one.series = processor.edits().newSeries();
		}
		NoteDice(processor).roll(plan, one.turning ? one.series : 0);
		one.loop.restart(turnOf(button));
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
			else if (one.loop.due(turnOf(b)))
				act(b);
		}
	}
}
