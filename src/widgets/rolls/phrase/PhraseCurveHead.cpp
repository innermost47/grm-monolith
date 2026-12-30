// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/rolls/phrase/PhraseCurveHead.h"
#include "widgets/rolls/phrase/PhraseCurve.h"
#include "models/window/ChoiceIconSet.hpp"
#include "models/window/ui.hpp"
#include "style/IconLibrary.h"

namespace { constexpr int ICON = 15, BUTTON = 18, ROW = 20, GAP = 3, EDGE = 5; }

PhraseCurveHead::PhraseCurveHead(PhraseSheet &sheet, const TrackKnobs &knobs, PhraseCurve &curve)
	: cross(ui::IconId::cross, "Delete this curve: the knob is given back"),
	  close(ui::IconId::caretUp, "Fold this curve down to a line"), unfold(ui::IconId::caretDown, "Open this curve"),
	  lock(ui::IconId::lockOpen, "Lock this curve: nothing changes it any more", IconButton::Behaviour::toggle, ui::IconId::lockClosed),
	  shapes(sheet, knobs, curve)
{
	cross.setName("Delete the curve");
	close.setName("Fold the curve");
	unfold.setName("Open the curve");
	lock.setName("Lock the curve");
	curve.shapesMenu = [this] { return shapes.menu(); };
	cross.onClick = [this] { if (onRemove) onRemove(); };
	close.onClick = unfold.onClick = [this] { if (onFold) onFold(); };
	lock.onClick = [this] { if (onLock) onLock(lock.getToggleState()); };
	for (auto *child : std::initializer_list<juce::Component *>{&cross, &close, &lock, &shapes})
		addAndMakeVisible(child);
	addChildComponent(unfold);
}

void PhraseCurveHead::show(const instrument::ControlView &view, juce::Colour ink, bool isFront, bool isFolded, bool isLocked)
{
	control = view;
	colour = ink;
	front = isFront;
	cross.setEnabled(!isLocked);
	shapes.setEnabled(!isLocked);
	lock.setToggleState(isLocked, juce::dontSendNotification);
	if (std::exchange(folded, isFolded) != isFolded)
		resized();
	repaint();
}

void PhraseCurveHead::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	g.setColour(juce::Colour(p.charcoal));
	g.fillRect(getLocalBounds());
	if (front)
	{
		g.setColour(colour);
		g.fillRect(getLocalBounds().removeFromLeft(3));
	}
	auto row = title;
	const auto ink = juce::Colour(control.heard ? p.warmWhite : p.mediumGrey);
	IconLibrary::getInstance().draw(g, ui::targetIcon(control.meaning), row.removeFromLeft(ICON).withSizeKeepingCentre(ICON, ICON).toFloat(), ink);
	row.removeFromLeft(4);
	g.setColour(ink);
	g.setFont(juce::FontOptions(ui::Typography{}.regular, juce::Font::bold));
	g.drawFittedText(control.label, row, juce::Justification::centredLeft, 1, 0.65f);
}

void PhraseCurveHead::resized()
{
	auto area = getLocalBounds().withTrimmedLeft(EDGE).withTrimmedRight(GAP);
	title = folded ? area : area.removeFromTop(ROW + GAP);
	const auto button = [](juce::Component &c, juce::Rectangle<int> place) { c.setBounds(place.withSizeKeepingCentre(BUTTON, juce::jmin(BUTTON, place.getHeight()))); };
	button(cross, title.removeFromLeft(BUTTON));
	const auto turn = title.removeFromRight(BUTTON);
	button(close, turn);
	button(unfold, turn);
	close.setVisible(!folded);
	unfold.setVisible(folded);
	title = title.reduced(GAP, 0);
	lock.setVisible(!folded);
	shapes.setVisible(!folded);
	auto row = area.withHeight(juce::jmin(area.getHeight(), ROW + 2)).withTrimmedTop(1);
	button(lock, row.removeFromRight(BUTTON));
	row.removeFromRight(GAP);
	shapes.setBounds(row);
}

void PhraseCurveHead::mouseUp(const juce::MouseEvent &e)
{
	if (e.mouseWasClicked() && title.contains(e.getPosition()) && onFold)
		onFold();
}
