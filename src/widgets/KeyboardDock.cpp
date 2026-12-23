// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "KeyboardDock.h"
#include "../models/ui.hpp"

namespace
{
	constexpr int PAD = 10, GAP = 6, SIDE = 280, SUBJECT = 38, LINE = 32, LETTER = 31;
	constexpr int OVER = RoomKeyView::HEIGHT, KEYS = 76; // what stands over the keys and the keys: they share the height so
	constexpr int MOST_RANGES = 72;						 // px: four lines need no more, the keys take the rest
	constexpr int FOLDED = SUBJECT + GAP + LINE, UNFOLDED = FOLDED + GAP + RoomKeySettings::HEIGHT;
}

int KeyboardDock::leastHeight() const { return 2 * PAD + FOLDED; }
int KeyboardDock::usualHeight(int, int) const { return 2 * PAD + juce::jmax(UNFOLDED, OVER + GAP + KEYS); }

KeyboardDock::KeyboardDock(UiContext &context)
	: DockedPanel("Keyboard dock", context.view.keyboard), ui(context), subject("Keyboard subject", {"Range", "Distance"}), letters(context, ModuleTabs::Size::Row), moves(context, instrument::ROOM_KEY_ID, juce::Colour(ui::palette().gold)),
	  keys(context), ranges(context), distances(context), mode(context.state, [this](bool heard, bool keyed)
	  {
		  moves.setEnabled(heard); // without a room, distance is only a level
		  distances.setEnabled(keyed);
	  })
{
	subject.button(0).setTooltip("The part of the keyboard that plays each module");
	subject.button(1).setTooltip("How far each module stands in the room, key by key");
	subject.onChoose = [this](int chosen) { ui.view.keyDistance.store(chosen == 1); };
	moves.setCaption("Keys move them");
	moves.getButton().setTooltip("The keys move the modules in the room, along these curves");
	for (auto *part : std::initializer_list<juce::Component *>{&subject, &letters, &moves, &keys, &ranges, &distances})
		addAndMakeVisible(part);
	refresh();
	ui.frames.add(this);
}

KeyboardDock::~KeyboardDock() { ui.frames.remove(this); }

void KeyboardDock::frame(double)
{
	if (isShowing() && (shownModule != ui.view.module.load() || shownDistance != ui.view.keyDistance.load()))
		refresh();
}

void KeyboardDock::refresh()
{
	shownModule = ui.view.module.load();
	shownDistance = ui.view.keyDistance.load();
	subject.choose(shownDistance ? 1 : 0, false);
	range.reset();
	distance.reset();
	if (shownDistance)
		addAndMakeVisible(*(distance = std::make_unique<RoomKeySettings>(ui, shownModule)));
	else
		addAndMakeVisible(*(range = std::make_unique<KeyRangeSettings>(ui, shownModule)));
	ranges.setVisible(!shownDistance);
	distances.setVisible(shownDistance);
	moves.setVisible(shownDistance);
	resized();
}

void KeyboardDock::paint(juce::Graphics &g) { ui::drawPanelFrame(g, getLocalBounds().toFloat()); }

void KeyboardDock::resized()
{
	auto area = getLocalBounds().reduced(PAD);
	auto side = area.removeFromLeft(SIDE);
	area.removeFromLeft(PAD);
	subject.setBounds(side.removeFromTop(SUBJECT));
	side.removeFromTop(GAP);
	auto line = side.removeFromTop(LINE);
	letters.setBounds(line.removeFromLeft(instrument::NUM_MODULES * LETTER));
	moves.setBounds(line.withTrimmedLeft(2 * GAP));
	side.removeFromTop(GAP);
	for (auto *shown : std::initializer_list<juce::Component *>{range.get(), distance.get()})
		if (shown != nullptr)
		{
			shown->setVisible(area.getHeight() >= UNFOLDED);
			shown->setBounds(side.withHeight(RoomKeySettings::HEIGHT));
		}
	const int over = (area.getHeight() - GAP) * OVER / (OVER + KEYS);
	keys.setBounds(area.removeFromBottom(area.getHeight() - GAP - (shownDistance ? over : juce::jmin(over, MOST_RANGES))));
	area.removeFromBottom(GAP);
	ranges.setBounds(area);
	distances.setBounds(area);
	ranges.lineUp(keys.getLayout());
	distances.lineUp(keys.getLayout().scale());
}
