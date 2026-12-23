// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PatternSelector.h"
#include "Deletion.h"
#include "../PluginProcessor.h"
#include "../core/PatternBank.h"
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
	constexpr float BANK_MARK_HEIGHT = 3.0f, BLINK_SECONDS = 0.33f;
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

PatternSelector::PatternSelector(UiContext &context) : ui(context), seqData(context.processor.getSequencerData()), edits(context.processor.edits())
{
	addAndMakeVisible(liveButton);
	liveButton.setClickingTogglesState(true);
	liveButton.setToggleState(seqData.liveMode.load(), juce::dontSendNotification);
	liveButton.setTooltip("Live: launch at the next bar; click the queued pattern again to cancel");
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
			seqData.livePendingPattern.store(-1);
			seqData.requestedSound.store(seqData.soundPattern.load());
		}
		edits.endSequence();
	};
	shownBank = instrument::PatternBank::bankOf(seqData.editedPattern.load());
	ui.frames.add(this);
}

PatternSelector::~PatternSelector() { ui.frames.remove(this); }

void PatternSelector::frame(double elapsed)
{
	const auto now = current();
	if (liveButton.getToggleState() != now.liveMode)
		liveButton.setToggleState(now.liveMode, juce::dontSendNotification);
	const bool before = blinkOn;
	blinkAge = now.pending >= 0 ? blinkAge + elapsed : 0.0;
	blinkOn = std::fmod(blinkAge, 2.0 * BLINK_SECONDS) < BLINK_SECONDS; // the queued pattern waits for its bar
	if (now == drawn && blinkOn == before)
		return;
	drawn = now;
	repaint();
}

PatternSelector::Shown PatternSelector::current() const
{
	Shown s;
	s.edited = seqData.editedPattern.load();
	s.playing = seqData.playingPattern.load();
	s.bank = shownBank;
	s.pending = seqData.livePendingPattern.load();
	s.liveMode = seqData.liveMode.load();
	for (int slot = 0; slot < instrument::SEQ_PATTERNS_PER_BANK; ++slot)
		if (seqData.isEdited(instrument::PatternBank::index(shownBank, slot)))
			s.used = static_cast<std::uint16_t>(s.used | (1u << slot));
	return s;
}

void PatternSelector::resized()
{
	auto area = getLocalBounds().toFloat();
	liveButton.setBounds(area.removeFromLeft(LIVE_WIDTH).toNearestInt());
	area.removeFromLeft(SECTION_GAP);
	const float banksWidth = BANK_WIDTH * instrument::SEQ_PATTERN_BANKS + CELL_GAP * (instrument::SEQ_PATTERN_BANKS - 1);
	banksArea = area.removeFromLeft(banksWidth);
	area.removeFromLeft(SECTION_GAP);
	slotsArea = area;
}

juce::Rectangle<float> PatternSelector::bankBounds(int bank) const
{
	return cellOf(banksArea, bank, instrument::SEQ_PATTERN_BANKS);
}

juce::Rectangle<float> PatternSelector::slotBounds(int slot) const
{
	return cellOf(slotsArea, slot, instrument::SEQ_PATTERNS_PER_BANK);
}

int PatternSelector::bankAt(juce::Point<float> position) const
{
	return cellIndexAt(banksArea, instrument::SEQ_PATTERN_BANKS, position);
}

int PatternSelector::slotAt(juce::Point<float> position) const
{
	return cellIndexAt(slotsArea, instrument::SEQ_PATTERNS_PER_BANK, position);
}

void PatternSelector::paint(juce::Graphics &g)
{
	using instrument::PatternBank;
	const int edited = seqData.editedPattern.load(), playing = seqData.playingPattern.load();
	const int pending = seqData.livePendingPattern.load();
	const juce::Colour accent(palette.gold), live(palette.goldLight);
	g.setFont(juce::FontOptions(LABEL_FONT, juce::Font::bold));

	for (int bank = 0; bank < instrument::SEQ_PATTERN_BANKS; ++bank)
	{
		const auto cell = bankBounds(bank);
		const bool shown = bank == shownBank;
		g.setColour(juce::Colour(shown ? palette.charcoalLight : palette.charcoalDark));
		g.fillRoundedRectangle(cell, CELL_CORNER);
		g.setColour(juce::Colour(shown ? palette.warmWhite : palette.mediumGrey));
		g.drawText(juce::String::charToString(static_cast<juce::juce_wchar>('A' + bank)), cell, juce::Justification::centred);
		// The banks holding the edited and the playing patterns, marked under their letter.
		if (bank == PatternBank::bankOf(edited))
		{
			g.setColour(accent);
			const float y = cell.getBottom() - BANK_MARK_HEIGHT;
			g.fillPath(BrushStroke::line({cell.getX() + cell.getWidth() * 0.22f, y}, {cell.getRight() - cell.getWidth() * 0.22f, y}, 1.6f * BANK_MARK_HEIGHT));
		}
		if (playing >= 0 && bank == PatternBank::bankOf(playing))
		{
			g.setColour(accent);
			g.drawRoundedRectangle(bankBounds(bank).reduced(0.5f), CELL_CORNER, PLAYING_BORDER);
		}
	}

	for (int slot = 0; slot < instrument::SEQ_PATTERNS_PER_BANK; ++slot)
	{
		const int pattern = PatternBank::index(shownBank, slot);
		const auto cell = slotBounds(slot);
		const bool isEdited = pattern == edited, isUsed = seqData.isEdited(pattern), isPlaying = pattern == playing;
		const auto idle = juce::Colour(slot == hoveredSlot ? palette.charcoalLight : palette.charcoalDark);
		g.setColour(isPlaying ? live : isEdited ? accent : idle);
		g.fillRoundedRectangle(cell, CELL_CORNER);
		g.setColour(juce::Colour(palette.darkGrey));
		g.drawRoundedRectangle(cell.reduced(0.5f), CELL_CORNER, 1.0f);
		if (isPlaying && pattern != pending)
		{
			g.setColour(accent);
			g.drawRoundedRectangle(cell.reduced(PLAYING_BORDER * 0.5f), CELL_CORNER, PLAYING_BORDER);
		}
		if (pattern == pending && blinkOn)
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

void PatternSelector::mouseDown(const juce::MouseEvent &e)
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
	const int pattern = instrument::PatternBank::index(shownBank, slot);
	if (e.mods.isPopupMenu())
		showMenu(pattern);
	else if (seqData.liveMode.load())
		queueLaunch(pattern);
	else
		edit(pattern);
}

void PatternSelector::queueLaunch(int pattern)
{
	if (!seqData.isPlaying.load() && !seqData.hostPlaying.load())
	{
		seqData.livePendingPattern.store(-1);
		seqData.requestedSound.store(pattern);
		seqData.selectPattern(pattern);
		blinkOn = true;
		patternsChanged();
		return;
	}

	const int pending = seqData.livePendingPattern.load();
	const int next = pending == pattern ? -1 : pattern;
	seqData.requestedSound.store(next >= 0 ? next : seqData.soundPattern.load());
	seqData.livePendingPattern.store(next);
	blinkOn = true;
	blinkAge = 0.0;
	repaint();
}

void PatternSelector::mouseMove(const juce::MouseEvent &e)
{
	const int slot = slotAt(e.position);
	if (slot == hoveredSlot)
		return;
	hoveredSlot = slot;
	if (slot >= 0)
	{
		const int pattern = instrument::PatternBank::index(shownBank, slot);
		setTooltip(juce::String(instrument::PatternBank::name(pattern)) + juce::String(juce::CharPointer_UTF8(ui::LABEL_SEPARATOR)) +
				   "key " + juce::String(instrument::Tuning::noteName(instrument::SEQ_PATTERN_KEY_FIRST + pattern)));
	}
	else
		setTooltip({});
	repaint();
}

void PatternSelector::mouseExit(const juce::MouseEvent &)
{
	hoveredSlot = -1;
	setTooltip({});
	repaint();
}

void PatternSelector::showSelectedBank()
{
	shownBank = instrument::PatternBank::bankOf(seqData.editedPattern.load());
	repaint();
}

void PatternSelector::edit(int pattern)
{
	if (pattern == seqData.editedPattern.load())
		return;
	seqData.selectPattern(pattern);
	patternsChanged();
}

void PatternSelector::showMenu(int pattern)
{
	using instrument::PatternBank;
	juce::PopupMenu menu;
	menu.addSectionHeader("Pattern " + juce::String(PatternBank::name(pattern)));
	menu.addItem(COPY, "Copy");
	menu.addItem(PASTE, "Paste", clipboard.has_value());
	menu.addItem(CLONE, "Clone to next free slot", PatternBank::cloneTarget(seqData, pattern) >= 0);
	menu.addSeparator();
	menu.addItem(CLEAR, "Clear", seqData.isEdited(pattern));

	menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(
						   localAreaToGlobal(slotBounds(instrument::PatternBank::slotOf(pattern)).toNearestInt())),
					   [safe = juce::Component::SafePointer<PatternSelector>(this), pattern](int result)
					   {
						   if (safe == nullptr)
							   return;
						   auto &self = *safe;
						   switch (result)
						   {
						   case COPY:
							   self.clipboard = PatternBank::copy(self.seqData, pattern);
							   return;
						   case PASTE:
							   self.edits.beginSequence(pattern);
							   PatternBank::paste(self.seqData, pattern, *self.clipboard);
							   break;
						   case CLONE:
							   if (const int target = PatternBank::cloneTarget(self.seqData, pattern); target >= 0)
							   {
								   self.edits.beginSequence(target);
								   PatternBank::clone(self.seqData, pattern);
								   self.seqData.selectPattern(target);
							   }
							   else
								   return;
							   break;
						   case CLEAR:
							   self.clear(pattern);
							   return;
						   default:
							   return;
						   }
						   self.edits.endSequence();
						   self.patternsChanged();
					   });
}

void PatternSelector::clear(int pattern)
{
	Deletion::ask(ui, *this, "Clear a pattern", "Clear the pattern " + juce::String(instrument::PatternBank::name(pattern)) + ": its steps, its phrases and its settings?" + Deletion::UNDO,
		[this, pattern]
		{
			edits.beginSequence(pattern);
			seqData.resetPattern(pattern);
			edits.endSequence();
			patternsChanged();
		}, "Clear");
}

void PatternSelector::patternsChanged()
{
	repaint();
	if (onPatternsChanged)
		onPatternsChanged();
}
