// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/rolls/phrase/PhraseAirHead.h"
#include "models/window/ChoiceIconSet.hpp"
#include "models/window/ui.hpp"
#include "style/IconLibrary.h"

namespace { constexpr int ICON = 15, BUTTON = 18, ROW = 20, GAP = 3, EDGE = 5, WELL = 28; } // px

PhraseAirHead::PhraseAirHead(UiContext &context)
	: ui(context), close(ui::IconId::caretUp, "Fold the air down to a line"), unfold(ui::IconId::caretDown, "Open the air"),
	  lock(ui::IconId::lockOpen, "Lock the breaths: nothing changes them any more", IconButton::Behaviour::toggle, ui::IconId::lockClosed),
	  find(ui::IconId::breathFind, "Find the breaths: writes a comma wherever the player would run out of air, in a rest or at the end of a long note")
{
	setName("Air head");
	close.setName("Fold the air");
	unfold.setName("Open the air");
	lock.setName("Lock the breaths");
	find.setName("Find the breaths");
	close.onClick = unfold.onClick = [this] { if (onFold) onFold(); };
	lock.onClick = [this] { if (onLock) onLock(lock.getToggleState()); };
	find.onClick = [this] { if (onFind) onFind(); };
	for (auto *child : std::initializer_list<juce::Component *>{&close, &lock, &find})
		addAndMakeVisible(child);
	addChildComponent(unfold);
}

void PhraseAirHead::show(int track, bool isFolded, bool isLocked, bool foreseen)
{
	if (std::exchange(module, track) != track)
	{
		habits = std::make_unique<BreathColumn>(ui, ui.modules.of(track), track);
		addAndMakeVisible(*habits);
		folded = !isFolded; // it is laid out again
	}
	habits->refresh();
	lock.setToggleState(isLocked, juce::dontSendNotification);
	find.setEnabled(foreseen && !isLocked);
	if (std::exchange(folded, isFolded) != isFolded)
		resized();
	repaint();
}

void PhraseAirHead::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	g.setColour(juce::Colour(p.charcoal));
	g.fillRect(getLocalBounds());
	auto row = title;
	const juce::Colour ink(p.warmWhite);
	IconLibrary::getInstance().draw(g, ui::targetIcon("breath"), row.removeFromLeft(ICON).withSizeKeepingCentre(ICON, ICON).toFloat(), ink);
	row.removeFromLeft(4);
	g.setColour(ink);
	g.setFont(juce::FontOptions(ui::Typography{}.regular, juce::Font::bold));
	g.drawText("Air", row, juce::Justification::centredLeft);
}

void PhraseAirHead::resized()
{
	auto area = getLocalBounds().withTrimmedLeft(EDGE).withTrimmedRight(GAP);
	title = folded ? area : area.removeFromTop(ROW + GAP);
	const auto button = [](juce::Component &c, juce::Rectangle<int> place) { c.setBounds(place.withSizeKeepingCentre(BUTTON, juce::jmin(BUTTON, place.getHeight()))); };
	const auto turn = title.removeFromRight(BUTTON);
	button(close, turn);
	button(unfold, turn);
	button(lock, title.removeFromRight(BUTTON));
	close.setVisible(!folded);
	unfold.setVisible(folded);
	lock.setVisible(!folded);
	title = title.withTrimmedLeft(BUTTON + GAP);
	auto row = area.withHeight(juce::jmin(area.getHeight(), WELL));
	find.setVisible(!folded);
	if (habits == nullptr)
		return;
	habits->setVisible(!folded);
	habits->setBounds(row.removeFromLeft(habits->icons().widthIn(row.getHeight())));
	row.removeFromLeft(GAP);
	find.setBounds(row.removeFromLeft(BUTTON + 4).withSizeKeepingCentre(BUTTON + 4, juce::jmin(BUTTON + 4, row.getHeight())));
}

void PhraseAirHead::mouseUp(const juce::MouseEvent &e)
{
	if (e.mouseWasClicked() && title.contains(e.getPosition()) && onFold)
		onFold();
}
