// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/keys/VoicingColumn.h"
#include "core/modules/ParameterRegistry.h"

using instrument::Voicing;

VoicingColumn::VoicingColumn(UiContext &context, ModuleControlWatcher &watched, int module)
	: ChoiceColumn(context, instrument::ParameterRegistry::modulePrefix(module) + "voicing", ui::moduleColour(module)), watcher(watched)
{
}

int VoicingColumn::heard(int value) const { return static_cast<int>(watcher.heardVoicing(static_cast<Voicing>(value))); }

void VoicingColumn::refresh()
{
	std::vector<ui::ChoiceButton> all;
	const auto add = [&](Voicing voicing, ui::IconId icon, const char *tip)
	{
		if (watcher.heardVoicing(voicing) == voicing)
			all.push_back({static_cast<int>(voicing), icon, tip});
	};
	if (watcher.choosesVoicing())
	{
		add(Voicing::Mono, ui::IconId::playOne, "One note at a time: the last key held");
		add(Voicing::MonoLegato, ui::IconId::playLegato, "Legato: one note at a time, and overlapping keys are joined");
		add(Voicing::Poly, ui::IconId::playChord, "Chords: as many notes as there are keys held");
		add(Voicing::PerWire, ui::IconId::playByString, "One note on each string, several strings at once, as on the instrument");
		add(Voicing::WireLegato, ui::IconId::playStringLegato, "One note on each string, and overlapping keys are joined on the same string");
	}
	offer(std::move(all));
}
