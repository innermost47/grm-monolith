// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/bodies/BreathColumn.h"
#include "core/modules/ParameterRegistry.h"
#include "core/player/BreathConstants.hpp"
#include "models/winds/Breathing.hpp"
#include "models/bodies/ExciterType.hpp"

BreathColumn::BreathColumn(UiContext &context, const ModuleControlWatcher &watched, int module)
	: ChoiceColumn(context, instrument::ParameterRegistry::modulePrefix(module) + instrument::breath::PARAMETER, ui::moduleColour(module)), watcher(watched)
{
}

void BreathColumn::refresh()
{
	if (!watcher.blows())
		return offer({});
	const bool sings = watcher.exciter() == instrument::ExciterVoice;
	offer({{instrument::EndlessBreath, ui::IconId::breathEndless, "Endless breath: the air never runs out"},
		   {instrument::RunsOut, ui::IconId::breathRunsOut, sings ? "Runs out of breath: the voice weakens, then the singer stops to breathe in" : "Runs out of breath: the lungs empty as the note lasts, then the player stops to breathe in"},
		   {instrument::CircularBreath, ui::IconId::breathCircular, sings ? "Breathes in time: a short breath that ends on a bar or on a beat" : "Circular breathing: the cheeks blow while the player breathes in through the nose"}});
}
