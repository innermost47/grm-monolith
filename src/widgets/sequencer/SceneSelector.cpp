// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/sequencer/SceneSelector.h"
#include "widgets/shell/Deletion.h"
#include "widgets/keys/MidiButtonMenu.h"
#include "PluginProcessor.h"
#include "core/scenes/SceneBank.h"
#include "core/scenes/SceneLaunch.h"
#include "core/tuning/Tuning.h"
#include "style/BrushStroke.h"

using instrument::MidiButtons;
using instrument::SceneBank;
namespace midibutton = instrument::midibutton;

namespace
{
	constexpr float LIVE_WIDTH = 58.0f;
	constexpr float BANK_WIDTH = 34.0f;
	constexpr float CELL_GAP = 4.0f;
	constexpr float SECTION_GAP = 10.0f;
	constexpr float CELL_CORNER = 10.0f;
	constexpr float BANK_MARK_HEIGHT = 3.0f;
	constexpr float LABEL_FONT = 14.0f;
	constexpr float PLAYING_BORDER = 1.5f;
}

SceneSelector::SceneSelector(UiContext &context)
	: ui(context), seqData(context.processor.getSequencerData()), edits(context.processor.edits()), slots(context, instrument::SEQ_SCENES_PER_BANK)
{
	for (int slot = 0; slot < instrument::SEQ_SCENES_PER_BANK; ++slot)
		ui.spots.add(slots, instrument::MappingTarget::button(midibutton::Slot + slot), [this, slot] { return slots.slotBounds(slot).toNearestInt(); });
	for (int bank = 0; bank < instrument::SEQ_SCENE_BANKS; ++bank)
		ui.spots.add(*this, instrument::MappingTarget::button(midibutton::Bank + bank), [this, bank] { return banks.cell(bank).toNearestInt(); });
	addAndMakeVisible(liveButton);
	liveButton.setClickingTogglesState(true);
	liveButton.setToggleState(seqData.liveMode.load(), juce::dontSendNotification);
	liveButton.setTooltip("Live: scenes and patterns start at the next bar, and appear then. A second click on the one that waits takes it back.");
	liveButton.setColour(juce::TextButton::buttonColourId, juce::Colour(ui::palette().charcoalDark));
	liveButton.setColour(juce::TextButton::buttonOnColourId, juce::Colour(ui::palette().gold).withAlpha(0.9f));
	liveButton.setColour(juce::TextButton::textColourOffId, juce::Colour(ui::palette().mediumGrey));
	liveButton.setColour(juce::TextButton::textColourOnId, juce::Colour(ui::palette().obsidian));
	liveButton.onClick = [this]
	{
		const bool enabled = liveButton.getToggleState();
		edits.beginSequence();
		seqData.liveMode.store(enabled);
		if (!enabled)
		{
			seqData.livePendingScene.store(-1);
			seqData.requestedSound.store(seqData.soundScene.load());
		}
		edits.endSequence();
	};
	slots.setName("Scene keys");
	slots.look = [this](int slot) { return lookOf(slot); };
	slots.tip = [this](int slot)
	{
		const int scene = sceneAt(slot);
		return "Scene " + juce::String(SceneBank::name(scene)) + juce::String(juce::CharPointer_UTF8(ui::LABEL_SEPARATOR)) + "key " + juce::String(instrument::Tuning::noteName(instrument::SEQ_SCENE_KEY_FIRST + scene)) +
			". A tempo, a sound, and the patterns of every track. Right-click: copy, paste, clone or clear it, MIDI Learn." +
			(ui.processor.getMidiLearnManager().buttons().isLinked(midibutton::Slot + slot) ? MidiButtonMenu::tip(ui, midibutton::Slot + slot) : juce::String());
	};
	slots.onPick = [this](int slot) { pick(sceneAt(slot)); };
	slots.onMenu = [this](int slot) { showMenu(slot); };
	addAndMakeVisible(slots);
	drawnEdited = seqData.editedScene.load();
	ui.frames.add(this);
}

SceneSelector::~SceneSelector() { ui.frames.remove(this); }

int SceneSelector::sceneAt(int slot) const { return SceneBank::index(ui.view.sceneBank.load(), slot); }

SlotLook SceneSelector::lookOf(int slot) const
{
	const int scene = sceneAt(slot);
	return {scene == seqData.editedScene.load(), scene == seqData.playingScene.load(), scene == seqData.livePendingScene.load(), seqData.isEdited(scene)};
}

void SceneSelector::frame(double)
{
	if (const bool live = seqData.liveMode.load(); liveButton.getToggleState() != live)
		liveButton.setToggleState(live, juce::dontSendNotification);
	const int edited = seqData.editedScene.load(), playing = seqData.playingScene.load();
	const int before = std::exchange(drawnEdited, edited);
	if (std::exchange(drawnBank, ui.view.sceneBank.load()) != ui.view.sceneBank.load() || before != edited)
		scenesChanged();
	else if (drawnPlaying != playing)
		repaint();
	drawnPlaying = playing;
}

void SceneSelector::resized()
{
	auto area = getLocalBounds().toFloat();
	liveButton.setBounds(area.removeFromLeft(LIVE_WIDTH).toNearestInt());
	area.removeFromLeft(SECTION_GAP);
	banks = {area.removeFromLeft(BANK_WIDTH * instrument::SEQ_SCENE_BANKS + CELL_GAP * (instrument::SEQ_SCENE_BANKS - 1)), instrument::SEQ_SCENE_BANKS, CELL_GAP};
	area.removeFromLeft(SECTION_GAP);
	slots.setBounds(area.toNearestInt());
}

void SceneSelector::paint(juce::Graphics &g)
{
	const auto &palette = ui::palette();
	const int edited = seqData.editedScene.load(), playing = seqData.playingScene.load();
	g.setFont(juce::FontOptions(LABEL_FONT, juce::Font::bold));
	for (int bank = 0; bank < banks.size(); ++bank)
	{
		const auto cell = banks.cell(bank);
		const bool shown = bank == ui.view.sceneBank.load();
		g.setColour(juce::Colour(shown ? palette.charcoalLight : palette.charcoalDark));
		g.fillRoundedRectangle(cell, CELL_CORNER);
		g.setColour(juce::Colour(shown ? palette.warmWhite : palette.mediumGrey));
		g.drawText(juce::String::charToString(static_cast<juce::juce_wchar>('A' + bank)), cell, juce::Justification::centred);
		// The banks holding the edited and the playing scenes, marked under their letter.
		g.setColour(juce::Colour(palette.gold));
		if (bank == SceneBank::bankOf(edited))
		{
			const float y = cell.getBottom() - BANK_MARK_HEIGHT;
			g.fillPath(BrushStroke::line({cell.getX() + cell.getWidth() * 0.22f, y}, {cell.getRight() - cell.getWidth() * 0.22f, y}, 1.6f * BANK_MARK_HEIGHT));
		}
		if (playing >= 0 && bank == SceneBank::bankOf(playing))
			g.drawRoundedRectangle(cell.reduced(0.5f), CELL_CORNER, PLAYING_BORDER);
	}
}

void SceneSelector::mouseDown(const juce::MouseEvent &e)
{
	const int bank = banks.at(e.position);
	if (bank < 0)
		return;
	if (e.mods.isPopupMenu())
		MidiButtonMenu::show(ui, *this, banks.cell(bank).toNearestInt(), midibutton::Bank + bank);
	else
		showBank(bank);
}

juce::String SceneSelector::getTooltip()
{
	const int bank = banks.at(getMouseXYRelative().toFloat());
	return bank < 0 ? juce::String() : MidiButtons::nameOf(midibutton::Bank + bank) + " of the scenes." + MidiButtonMenu::tip(ui, midibutton::Bank + bank);
}

void SceneSelector::showBank(int bank)
{
	ui.view.sceneBank.store(bank);
	slots.refresh();
	repaint();
}

void SceneSelector::showSelectedBank() { showBank(SceneBank::bankOf(seqData.editedScene.load())); }

void SceneSelector::pick(int scene)
{
	instrument::SceneLaunch::pick(seqData, scene);
	if (seqData.editedScene.load() != drawnEdited)
		scenesChanged();
}

void SceneSelector::showMenu(int slot)
{
	const int scene = sceneAt(slot);
	SlotMenu::show(slots, slot, {"Scene " + juce::String(SceneBank::name(scene)), clipboard.has_value(), SceneBank::cloneTarget(seqData, scene) >= 0, seqData.isEdited(scene)},
		[this, scene](SlotMenu::Act wanted) { act(wanted, scene); },
		MidiButtonMenu::extra(ui, slots, slots.slotBounds(slot).toNearestInt(), midibutton::Slot + slot));
}

void SceneSelector::act(SlotMenu::Act wanted, int scene)
{
	switch (wanted)
	{
	case SlotMenu::Act::Copy:
		clipboard = SceneBank::copy(seqData, scene);
		return;
	case SlotMenu::Act::Paste:
		edits.beginSequence(scene);
		SceneBank::paste(seqData, scene, *clipboard);
		break;
	case SlotMenu::Act::Clone:
	{
		const int target = SceneBank::cloneTarget(seqData, scene);
		if (target < 0)
			return;
		edits.beginSequence(target);
		SceneBank::clone(seqData, scene);
		seqData.selectScene(target);
		break;
	}
	case SlotMenu::Act::Clear:
		return clear(scene);
	case SlotMenu::Act::Spread:
		return; // offered by patterns alone
	}
	edits.endSequence();
	scenesChanged();
}

void SceneSelector::clear(int scene)
{
	Deletion::ask(ui, *this, "Clear a scene", "Clear the scene " + juce::String(SceneBank::name(scene)) + ": every pattern of its tracks, and its settings?" + Deletion::UNDO,
		[this, scene]
		{
			edits.beginSequence(scene);
			seqData.clearScene(scene);
			edits.endSequence();
			scenesChanged();
		}, "Clear");
}

void SceneSelector::scenesChanged()
{
	drawnEdited = seqData.editedScene.load();
	slots.refresh();
	repaint();
	if (onScenesChanged)
		onScenesChanged();
}
