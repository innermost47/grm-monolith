// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "SceneSelector.h"
#include "Deletion.h"
#include "../PluginProcessor.h"
#include "../core/SceneBank.h"
#include "../core/Tuning.h"
#include "../style/BrushStroke.h"

namespace
{
	constexpr float LIVE_WIDTH = 58.0f;
	constexpr float BANK_WIDTH = 34.0f;
	constexpr float CELL_GAP = 4.0f;
	constexpr float SECTION_GAP = 10.0f;
	constexpr float CELL_CORNER = 10.0f;
	constexpr float USED_MARK_SIZE = 4.0f;
	constexpr float BANK_MARK_HEIGHT = 3.0f;
	constexpr float LABEL_FONT = 14.0f;
	constexpr float PLAYING_BORDER = 1.5f;

	enum MenuItem
	{
		COPY = 1,
		PASTE,
		CLONE,
		CLEAR
	};

	// The i-th of `count` cells sharing `area`, with CELL_GAP between them.
	juce::Rectangle<float> cellOf(juce::Rectangle<float> area, int index, int count)
	{
		const float width = (area.getWidth() - CELL_GAP * static_cast<float>(count - 1)) / static_cast<float>(count);
		return {area.getX() + static_cast<float>(index) * (width + CELL_GAP), area.getY(), width, area.getHeight()};
	}

	int cellIndexAt(juce::Rectangle<float> area, int count, juce::Point<float> position)
	{
		for (int i = 0; i < count; ++i)
			if (cellOf(area, i, count).contains(position))
				return i;
		return -1;
	}
}

SceneSelector::SceneSelector(UiContext &context) : ui(context), seqData(context.processor.getSequencerData()), edits(context.processor.edits())
{
	addAndMakeVisible(liveButton);
	liveButton.setClickingTogglesState(true);
	liveButton.setToggleState(seqData.liveMode.load(), juce::dontSendNotification);
	liveButton.setTooltip("Live: launch at the next bar; a second click on the queued scene cancels");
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
	shownBank = instrument::SceneBank::bankOf(seqData.editedScene.load());
	ui.frames.add(this);
}

SceneSelector::~SceneSelector() { ui.frames.remove(this); }

void SceneSelector::frame(double)
{
	const auto now = current();
	if (liveButton.getToggleState() != now.liveMode)
		liveButton.setToggleState(now.liveMode, juce::dontSendNotification);
	const bool before = blinkOn;
	blinkOn = now.pending < 0 || ui.beat.lit(); // the queued scene waits for its bar
	if (now == drawn && blinkOn == before)
		return;
	drawn = now;
	repaint();
}

SceneSelector::Shown SceneSelector::current() const
{
	Shown s;
	s.edited = seqData.editedScene.load();
	s.playing = seqData.playingScene.load();
	s.bank = shownBank;
	s.pending = seqData.livePendingScene.load();
	s.liveMode = seqData.liveMode.load();
	for (int slot = 0; slot < instrument::SEQ_SCENES_PER_BANK; ++slot)
		if (seqData.isEdited(instrument::SceneBank::index(shownBank, slot)))
			s.used = static_cast<std::uint16_t>(s.used | (1u << slot));
	return s;
}

void SceneSelector::resized()
{
	auto area = getLocalBounds().toFloat();
	liveButton.setBounds(area.removeFromLeft(LIVE_WIDTH).toNearestInt());
	area.removeFromLeft(SECTION_GAP);
	const float banksWidth = BANK_WIDTH * instrument::SEQ_SCENE_BANKS + CELL_GAP * (instrument::SEQ_SCENE_BANKS - 1);
	banksArea = area.removeFromLeft(banksWidth);
	area.removeFromLeft(SECTION_GAP);
	slotsArea = area;
}

juce::Rectangle<float> SceneSelector::bankBounds(int bank) const
{
	return cellOf(banksArea, bank, instrument::SEQ_SCENE_BANKS);
}

juce::Rectangle<float> SceneSelector::slotBounds(int slot) const
{
	return cellOf(slotsArea, slot, instrument::SEQ_SCENES_PER_BANK);
}

int SceneSelector::bankAt(juce::Point<float> position) const
{
	return cellIndexAt(banksArea, instrument::SEQ_SCENE_BANKS, position);
}

int SceneSelector::slotAt(juce::Point<float> position) const
{
	return cellIndexAt(slotsArea, instrument::SEQ_SCENES_PER_BANK, position);
}

void SceneSelector::paint(juce::Graphics &g)
{
	using instrument::SceneBank;
	const int edited = seqData.editedScene.load(), playing = seqData.playingScene.load();
	const int pending = seqData.livePendingScene.load();
	const juce::Colour accent(palette.gold), live(palette.goldLight);
	g.setFont(juce::FontOptions(LABEL_FONT, juce::Font::bold));

	for (int bank = 0; bank < instrument::SEQ_SCENE_BANKS; ++bank)
	{
		const auto cell = bankBounds(bank);
		const bool shown = bank == shownBank;
		g.setColour(juce::Colour(shown ? palette.charcoalLight : palette.charcoalDark));
		g.fillRoundedRectangle(cell, CELL_CORNER);
		g.setColour(juce::Colour(shown ? palette.warmWhite : palette.mediumGrey));
		g.drawText(juce::String::charToString(static_cast<juce::juce_wchar>('A' + bank)), cell, juce::Justification::centred);
		// The banks holding the edited and the playing scenes, marked under their letter.
		if (bank == SceneBank::bankOf(edited))
		{
			g.setColour(accent);
			const float y = cell.getBottom() - BANK_MARK_HEIGHT;
			g.fillPath(BrushStroke::line({cell.getX() + cell.getWidth() * 0.22f, y}, {cell.getRight() - cell.getWidth() * 0.22f, y}, 1.6f * BANK_MARK_HEIGHT));
		}
		if (playing >= 0 && bank == SceneBank::bankOf(playing))
		{
			g.setColour(accent);
			g.drawRoundedRectangle(bankBounds(bank).reduced(0.5f), CELL_CORNER, PLAYING_BORDER);
		}
	}

	for (int slot = 0; slot < instrument::SEQ_SCENES_PER_BANK; ++slot)
	{
		const int scene = SceneBank::index(shownBank, slot);
		const auto cell = slotBounds(slot);
		const bool isEdited = scene == edited, isUsed = seqData.isEdited(scene), isPlaying = scene == playing;
		const auto idle = juce::Colour(slot == hoveredSlot ? palette.charcoalLight : palette.charcoalDark);
		g.setColour(isPlaying ? live : isEdited ? accent : idle);
		g.fillRoundedRectangle(cell, CELL_CORNER);
		g.setColour(juce::Colour(palette.darkGrey));
		g.drawRoundedRectangle(cell.reduced(0.5f), CELL_CORNER, 1.0f);
		if (isPlaying && scene != pending)
		{
			g.setColour(accent);
			g.drawRoundedRectangle(cell.reduced(PLAYING_BORDER * 0.5f), CELL_CORNER, PLAYING_BORDER);
		}
		if (scene == pending && blinkOn)
		{
			g.setColour(accent);
			g.drawRoundedRectangle(cell.reduced(0.8f), CELL_CORNER, 2.0f);
		}
		const bool lit = isEdited || isPlaying;
		g.setColour(lit ? juce::Colour(palette.obsidian) : juce::Colour(isUsed ? palette.warmWhite : palette.darkGrey));
		g.drawText(juce::String(slot + 1), cell, juce::Justification::centred);
		if (isUsed && !lit)
		{
			g.setColour(accent);
			g.fillEllipse(juce::Rectangle<float>(USED_MARK_SIZE, USED_MARK_SIZE)
							  .withCentre({cell.getCentreX(), cell.getBottom() - USED_MARK_SIZE}));
		}
	}
}

void SceneSelector::mouseDown(const juce::MouseEvent &e)
{
	if (const int bank = bankAt(e.position); bank >= 0)
	{
		shownBank = bank;
		repaint();
		return;
	}
	const int slot = slotAt(e.position);
	if (slot < 0)
		return;
	const int scene = instrument::SceneBank::index(shownBank, slot);
	if (e.mods.isPopupMenu())
		showMenu(scene);
	else if (seqData.liveMode.load())
		queueLaunch(scene);
	else
		edit(scene);
}

void SceneSelector::queueLaunch(int scene)
{
	if (!seqData.isPlaying.load() && !seqData.hostPlaying.load())
	{
		seqData.livePendingScene.store(-1);
		seqData.requestedSound.store(scene);
		seqData.selectScene(scene);
		blinkOn = true;
		scenesChanged();
		return;
	}

	const int pending = seqData.livePendingScene.load();
	const int next = pending == scene ? -1 : scene;
	seqData.requestedSound.store(next >= 0 ? next : seqData.soundScene.load());
	seqData.livePendingScene.store(next);
	blinkOn = true;
	repaint();
}

void SceneSelector::mouseMove(const juce::MouseEvent &e)
{
	const int slot = slotAt(e.position);
	if (slot == hoveredSlot)
		return;
	hoveredSlot = slot;
	if (slot >= 0)
	{
		const int scene = instrument::SceneBank::index(shownBank, slot);
		setTooltip(juce::String(instrument::SceneBank::name(scene)) + juce::String(juce::CharPointer_UTF8(ui::LABEL_SEPARATOR)) +
				   "key " + juce::String(instrument::Tuning::noteName(instrument::SEQ_SCENE_KEY_FIRST + scene)));
	}
	else
		setTooltip({});
	repaint();
}

void SceneSelector::mouseExit(const juce::MouseEvent &)
{
	hoveredSlot = -1;
	setTooltip({});
	repaint();
}

void SceneSelector::showSelectedBank()
{
	shownBank = instrument::SceneBank::bankOf(seqData.editedScene.load());
	repaint();
}

void SceneSelector::edit(int scene)
{
	if (scene == seqData.editedScene.load())
		return;
	seqData.selectScene(scene);
	scenesChanged();
}

void SceneSelector::showMenu(int scene)
{
	using instrument::SceneBank;
	juce::PopupMenu menu;
	menu.addSectionHeader("Scene " + juce::String(SceneBank::name(scene)));
	menu.addItem(COPY, "Copy");
	menu.addItem(PASTE, "Paste", clipboard.has_value());
	menu.addItem(CLONE, "Clone to next free slot", SceneBank::cloneTarget(seqData, scene) >= 0);
	menu.addSeparator();
	menu.addItem(CLEAR, "Clear", seqData.isEdited(scene));

	menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(
						   localAreaToGlobal(slotBounds(instrument::SceneBank::slotOf(scene)).toNearestInt())),
					   [safe = juce::Component::SafePointer<SceneSelector>(this), scene](int result)
					   {
						   if (safe == nullptr)
							   return;
						   auto &self = *safe;
						   switch (result)
						   {
						   case COPY:
							   self.clipboard = SceneBank::copy(self.seqData, scene);
							   return;
						   case PASTE:
							   self.edits.beginSequence(scene);
							   SceneBank::paste(self.seqData, scene, *self.clipboard);
							   break;
						   case CLONE:
							   if (const int target = SceneBank::cloneTarget(self.seqData, scene); target >= 0)
							   {
								   self.edits.beginSequence(target);
								   SceneBank::clone(self.seqData, scene);
								   self.seqData.selectScene(target);
							   }
							   else
								   return;
							   break;
						   case CLEAR:
							   self.clear(scene);
							   return;
						   default:
							   return;
						   }
						   self.edits.endSequence();
						   self.scenesChanged();
					   });
}

void SceneSelector::clear(int scene)
{
	Deletion::ask(ui, *this, "Clear a scene", "Clear the scene " + juce::String(instrument::SceneBank::name(scene)) + ": its steps, its phrases and its settings?" + Deletion::UNDO,
		[this, scene]
		{
			edits.beginSequence(scene);
			seqData.resetScene(scene);
			edits.endSequence();
			scenesChanged();
		}, "Clear");
}

void SceneSelector::scenesChanged()
{
	repaint();
	if (onScenesChanged)
		onScenesChanged();
}
