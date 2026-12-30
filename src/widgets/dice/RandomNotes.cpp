// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/dice/RandomNotes.h"
#include "PluginProcessor.h"
#include "core/dice/NoteDice.h"

using namespace instrument;

bool RandomNotes::canDraw(UiContext &ui, PatternId id) { return NoteDice(ui.processor).canDraw(id); }

juce::String RandomNotes::followers(UiContext &ui, int track)
{
	return NoteDice::named(NoteDice(ui.processor).one(track), [track](PatternId id) { return id.track != track; });
}

void RandomNotes::roll(UiContext &ui, juce::Component &shown, int track) { run(ui, shown, midibutton::Dice + track, NoteDice(ui.processor).one(track)); }
void RandomNotes::rollAll(UiContext &ui, juce::Component &shown) { run(ui, shown, midibutton::DiceAll, NoteDice(ui.processor).every()); }

void RandomNotes::run(UiContext &ui, juce::Component &shown, int button, const DrawPlan &plan)
{
	if (auto &pads = ui.processor.dicePads(); pads.isTurning(button))
		return pads.stop(button);
	if (plan.order().empty())
		return;
	NoteDice(ui.processor).roll(plan);
	shown.repaint();
}
