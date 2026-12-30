// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/sequencer/steps/StepPen.h"
#include "PluginProcessor.h"
#include "widgets/shell/Deletion.h"

StepPen::StepPen(UiContext &context, const StepHand &striking, int m) : ui(context), hand(striking), module(m), preview(context, m) {}

void StepPen::place(instrument::StepState &step) const
{
	if (!step.gate.load() && hand.kit().plays())
		step.note.store(hand.kit().playing(step.note.load())); // a silent key would write nothing
	step.gate.store(true);
}

void StepPen::hear(int index)
{
	auto &data = ui.processor.getSequencerData();
	const auto &step = data.steps(module)[static_cast<std::size_t>(index)];
	preview.once(step.note.load(), step.velocity.load(), data.touch(data.shown(module), index));
}

void StepPen::remove(juce::Component &from, int index, std::function<void()> then)
{
	auto &processor = ui.processor;
	Deletion::askDetail(ui, from, "Delete a note", "Delete the note of step " + juce::String(index + 1) + "?" + Deletion::UNDO,
		[&processor, &step = processor.getSequencerData().steps(module)[static_cast<std::size_t>(index)], then = std::move(then)]
		{
			processor.edits().beginSequence();
			instrument::SequencerData::silence(step);
			processor.edits().endSequence();
			then();
		});
}
