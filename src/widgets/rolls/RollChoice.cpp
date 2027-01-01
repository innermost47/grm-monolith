// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/rolls/RollChoice.h"
#include "PluginProcessor.h"
#include "core/modules/ParameterRegistry.h"
#include "core/rolls/RollSwitch.h"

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
	return data.rollOf(data.shown(track));
}

bool RollChoice::isDue(const UiContext &ui, int track)
{
	const auto &data = ui.processor.getSequencerData();
	const auto &module = ui.modules.of(track);
	return !module.bodyOff() && !module.playsItself() && !data.choseRoll(data.shown(track));
}

const char *RollChoice::refusal(const UiContext &ui, int track, RollKind kind)
{
	const auto &module = ui.modules.of(track);
	return kind == RollKind::Strings && !module.isTanpura() ? "Needs a tanpura" : kind == RollKind::Flute && !module.isFlute() ? "Needs a flute" : kind == RollKind::Voice && !module.isSinger() ? "Needs a voice" : "";
}

void RollChoice::take(UiContext &ui, int track, RollKind kind)
{
	if (*refusal(ui, track, kind) != 0)
		return;
	const bool alone = kind == RollKind::Strings;
	ui.processor.edits().asOne([&]
	{
		if (playsItself(ui, track) != alone)
			if (auto *itself = ui.state.getParameter(juce::String(instrument::ParameterRegistry::modulePrefix(track)) + instrument::AUTO_TANPURA_ID))
				ui.processor.edits().changeSound([&] { itself->setValueNotifyingHost(alone ? 1.0f : 0.0f); });
		const auto &data = ui.processor.getSequencerData();
		if (!alone && (of(ui, track) != kind || !data.isEdited(data.shown(track)))) // on a blank pattern too, it is then its own
			write(ui, track, kind);
	});
}

void RollChoice::write(UiContext &ui, int track, RollKind kind)
{
	auto &data = ui.processor.getSequencerData();
	const auto pattern = data.shown(track);
	ui.processor.edits().beginSequence();
	const auto current = data.phrases.get(pattern);
	data.phrases.set(pattern, instrument::RollSwitch::to(kind, current.get(), data.steps(pattern), data.trackGrid(pattern)));
	ui.processor.edits().endSequence();
}
