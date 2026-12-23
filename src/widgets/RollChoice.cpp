// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "RollChoice.h"
#include "../PluginProcessor.h"
#include "../core/ParameterRegistry.h"
#include "../core/RollSwitch.h"

using instrument::RollKind;

namespace
{
	bool playsItself(const UiContext &ui, int track) { return ui.modules.of(track).playsItself(); }
}

RollKind RollChoice::of(const UiContext &ui, int track)
{
	if (playsItself(ui, track))
		return RollKind::Strings;
	const auto &data = ui.processor.getSequencerData();
	return instrument::RollSwitch::of(data.phrases.get(data.editedPattern.load(), track).get());
}

const char *RollChoice::refusal(const UiContext &ui, int track, RollKind kind)
{
	return kind == RollKind::Strings && !ui.modules.of(track).isTanpura() ? "Needs a tanpura" : "";
}

void RollChoice::take(UiContext &ui, int track, RollKind kind)
{
	if (*refusal(ui, track, kind) != 0 || of(ui, track) == kind)
		return;
	const bool alone = kind == RollKind::Strings;
	if (playsItself(ui, track) != alone)
		if (auto *itself = ui.state.getParameter(juce::String(instrument::ParameterRegistry::modulePrefix(track)) + instrument::AUTO_TANPURA_ID))
			ui.processor.edits().changeSound([&] { itself->setValueNotifyingHost(alone ? 1.0f : 0.0f); });
	if (!alone && of(ui, track) != kind)
		write(ui, track, kind);
}

void RollChoice::write(UiContext &ui, int track, RollKind kind)
{
	auto &data = ui.processor.getSequencerData();
	const int pattern = data.editedPattern.load();
	ui.processor.edits().beginSequence();
	const auto current = data.phrases.get(pattern, track);
	data.phrases.set(pattern, track, instrument::RollSwitch::to(kind, current.get(), data.steps(pattern, track), data.trackGrid(pattern, track), instrument::SEQ_DEFAULT_NOTES[track]));
	ui.processor.edits().endSequence();
}
