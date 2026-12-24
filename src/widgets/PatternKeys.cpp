// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PatternKeys.h"
#include "Deletion.h"
#include "../PluginProcessor.h"
#include "../core/ParameterRegistry.h"
#include "../core/PatternBank.h"

using instrument::PatternBank;
using instrument::PatternId;

namespace
{
	constexpr int TALLEST = 30; // px
	juce::String nameOf(PatternId id) { return "Pattern " + juce::String(id.pattern + 1) + " of " + juce::String(instrument::MODULE_NAMES[id.track]); }
}

PatternKeys::PatternKeys(UiContext &context, int m, instrument::SequenceClipboard &copied)
	: ui(context), module(m), data(context.processor.getSequencerData()), clipboard(copied), row(context, instrument::SEQ_PATTERNS)
{
	row.look = [this](int slot) { return lookOf(slot); };
	row.tip = [this](int slot)
	{
		return nameOf(idOf(slot)) + (data.liveMode.load() ? ". A click launches it at the next bar, where it appears; a second click keeps the one that plays." : ". A click plays it from the next bar, the other tracks go on.") +
			" Right-click: copy, paste, clone or clear it.";
	};
	row.onPick = [this](int slot) { pick(idOf(slot)); };
	row.onMenu = [this](int slot) { showMenu(slot); };
	addAndMakeVisible(row);
	setModule(m);
}

void PatternKeys::setModule(int shown)
{
	module = shown;
	setName(juce::String(instrument::ParameterRegistry::modulePrefix(module)) + "patterns");
	row.setModule(module);
}

void PatternKeys::resized() { row.setBounds(getLocalBounds().withSizeKeepingCentre(getWidth(), juce::jmin(TALLEST, getHeight()))); }

SlotLook PatternKeys::lookOf(int slot) const
{
	const auto id = idOf(slot);
	const bool plays = data.heardOn(module).scene == id.scene, heard = data.hears(id);
	return {data.shown(module) == id, heard, plays && !heard && data.chosen(id.scene, module) == id, data.isEdited(id)};
}

void PatternKeys::pick(PatternId id)
{
	const bool again = data.launches(id) && data.chosen(id.scene, module) == id; // it was waiting for its bar
	data.choose(again ? data.heardOn(module) : id);
}

template <class Change>
void PatternKeys::edit(PatternId id, Change change)
{
	ui.processor.edits().beginSequence(id.scene == data.editedScene.load() ? -1 : id.scene); // its patterns alone, or the whole of a scene out of sight
	change();
	ui.processor.edits().endSequence();
	data.show(id);
}

SlotOffer PatternKeys::offerOf(PatternId id) const { return {nameOf(id), clipboard.hasPattern, PatternBank::cloneTarget(data, id).valid(), data.isEdited(id)}; }

void PatternKeys::showMenu(int slot)
{
	const auto id = idOf(slot);
	SlotMenu::show(row, slot, offerOf(id), [this, id](SlotMenu::Act wanted) { act(wanted, id); });
}

void PatternKeys::act(SlotMenu::Act wanted, PatternId id)
{
	switch (wanted)
	{
	case SlotMenu::Act::Copy:
		clipboard.pattern = PatternBank::copy(data, id);
		clipboard.hasPattern = true;
		return;
	case SlotMenu::Act::Paste:
		return edit(id, [&] { PatternBank::paste(data, id, clipboard.pattern); });
	case SlotMenu::Act::Clone:
		if (const auto free = PatternBank::cloneTarget(data, id); free.valid())
			edit(free, [&] { PatternBank::paste(data, free, PatternBank::copy(data, id)); });
		return;
	case SlotMenu::Act::Clear:
		return clear(id);
	}
}

void PatternKeys::clear(PatternId id)
{
	Deletion::ask(ui, *this, "Clear a pattern", "Clear " + nameOf(id).replaceSection(0, 1, "p") + ": its steps, its notes and its curves?" + Deletion::UNDO,
		[this, id] { edit(id, [&] { data.resetPattern(id); }); }, "Clear");
}
