// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/sequencer/PatternKeys.h"
#include "widgets/shell/Deletion.h"
#include "PluginProcessor.h"
#include "core/modules/ParameterRegistry.h"
#include "core/sequencer/PatternBank.h"
#include "core/sequencer/PatternInstruments.h"

using instrument::PatternBank;
using instrument::PatternId;
using instrument::PatternInstrument;
using instrument::PatternInstruments;
using instrument::PatternSnapshot;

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
		const auto id = idOf(slot);
		const auto plays = instrumentOf(id);
		return nameOf(id) + (plays.isEmpty() ? plays : ", played by " + plays) + (data.launches(id) ? ". A click launches it at the next bar, where it appears; a second click keeps the one that plays." : ". A click switches this track immediately. Other tracks keep playing.") +
			" An instrument chosen here is for this pattern. Right-click: copy, paste, clone or clear it.";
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
	const auto current = data.runningPattern(module);
	const bool plays = current.scene == id.scene, heard = current == id;
	return {data.shown(module) == id, heard, data.liveMode.load() && plays && !heard && data.chosen(id.scene, module) == id, data.isEdited(id)};
}

void PatternKeys::pick(PatternId id)
{
	const bool again = data.launches(id) && data.chosen(id.scene, module) == id; // it was waiting for its bar
	data.choose(again ? data.heardOn(module) : id);
	ui.processor.syncSceneSound();
	ui.processor.followRolls();
}

template <class Change>
void PatternKeys::edit(PatternId id, Change change)
{
	ui.processor.edits().beginSequence(id.scene == data.editedScene.load() ? -1 : id.scene); // its patterns alone, or the whole of a scene out of sight
	change();
	ui.processor.edits().endSequence();
	data.show(id);
}

SlotOffer PatternKeys::offerOf(PatternId id) const
{
	const auto sound = id.track < instrument::NUM_MODULES ? data.sounds.get(id.scene) : std::nullopt;
	const bool several = sound && !sound->instruments[static_cast<std::size_t>(id.track)].others.empty();
	return {nameOf(id), clipboard.hasPattern, PatternBank::cloneTarget(data, id).valid(), data.isEdited(id) || data.hasSettings(id),
			several ? "Give its instrument to every pattern (" + instrumentOf(id) + ")" : juce::String()};
}

juce::String PatternKeys::instrumentOf(PatternId id) const
{
	const auto played = ui.processor.instrumentOf(id);
	return played ? PatternInstruments::nameOf(played->part) : juce::String();
}

void PatternKeys::write(PatternId id, const PatternSnapshot::Shared &pattern, const std::optional<PatternInstrument> &instrument)
{
	edit(id, [&]
	{
		PatternBank::paste(data, id, pattern);
		if (instrument)
			ui.processor.edits().bringInstrument(id, *instrument);
	});
}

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
		clipboard.instrument = ui.processor.instrumentOf(id);
		return;
	case SlotMenu::Act::Paste:
		return write(id, clipboard.pattern, clipboard.instrument);
	case SlotMenu::Act::Clone:
		if (const auto free = PatternBank::cloneTarget(data, id); free.valid())
			write(free, PatternBank::copy(data, id), ui.processor.instrumentOf(id));
		return;
	case SlotMenu::Act::Spread:
		return ui.processor.edits().changeWholeSound([&] { ui.processor.spreadInstrument(id); });
	case SlotMenu::Act::Clear:
		return clear(id);
	}
}

void PatternKeys::clear(PatternId id)
{
	Deletion::ask(ui, *this, "Clear a pattern", "Clear " + nameOf(id).replaceSection(0, 1, "p") + ": its steps, its notes and its curves?" + Deletion::UNDO,
		[this, id] { edit(id, [&] { data.clearPattern(id); }); }, "Clear");
}
