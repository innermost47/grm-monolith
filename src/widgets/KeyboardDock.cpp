// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "KeyboardDock.h"
#include "../models/ui.hpp"

namespace
{
	constexpr int PAD = 10, GAP = 6, KEYS = 76, SIDE = 280, SUBJECT = 38, LETTER = 31;
	constexpr int LEFT = SUBJECT + GAP + 32 + GAP + RoomKeySettings::HEIGHT, RIGHT = RoomKeyView::HEIGHT + GAP + KEYS;
}

int KeyboardDock::preferredHeight() { return 2 * PAD + juce::jmax(LEFT, RIGHT); }

KeyboardDock::KeyboardDock(UiContext &context)
	: ui(context), subject("Keyboard subject", {"Range", "Distance"}), letters(context, ModuleTabs::Size::Row), moves(context, instrument::ROOM_KEY_ID, juce::Colour(ui::palette().gold)),
	  keys(context), ranges(context), distances(context), mode(context.state, [this](bool heard, bool keyed)
	  {
		  moves.setEnabled(heard); // without a room, distance is only a level
		  distances.setEnabled(keyed);
	  })
{
	setName("Keyboard dock");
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
	auto settings = side.removeFromBottom(RoomKeySettings::HEIGHT);
	for (auto *shown : std::initializer_list<juce::Component *>{range.get(), distance.get()})
		if (shown != nullptr)
			shown->setBounds(settings);
	side.removeFromBottom(GAP);
	letters.setBounds(side.removeFromLeft(instrument::NUM_MODULES * LETTER));
	moves.setBounds(side.withTrimmedLeft(2 * GAP));
	keys.setBounds(area.removeFromBottom(KEYS));
	area.removeFromBottom(GAP);
	ranges.setBounds(area);
	distances.setBounds(area);
	ranges.lineUp(keys.getLayout());
	distances.lineUp(keys.getLayout().scale());
}
