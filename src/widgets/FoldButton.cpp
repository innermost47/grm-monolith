// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "FoldButton.h"
#include "../core/ParameterRegistry.h"
#include "../models/ui.hpp"
#include "../style/IconLibrary.h"
#include "../style/TextWidth.h"
#include "TrackHead.hpp"

namespace
{
	constexpr float OPEN_NAME = 17.0f, CORNER = 7.0f;
	constexpr int MOST_NAME = 22, OUT = 4, AFTER_ARROW = 3; // px: the height of the colour under the name, how far the arrow stands out of the names, what is left after it
}

FoldButton::FoldButton(UiContext &context, int m, Track shown) : juce::Button(juce::String(instrument::ParameterRegistry::modulePrefix(m)) + "track_fold"), ui(context), module(m), track(shown)
{
	setWantsKeyboardFocus(false); // the track hears the shortcuts
	setMouseCursor(juce::MouseCursor::PointingHandCursor);
	ui.frames.add(this);
}

FoldButton::~FoldButton() { ui.frames.remove(this); }

juce::Font FoldButton::font() const { return juce::FontOptions(track == Track::Open ? OPEN_NAME : ui::Typography{}.regular, juce::Font::bold); }
int FoldButton::nameStart() const { return trackHead::LEFT + (alone ? 0 : trackHead::ARROW + trackHead::NAME_PAD + AFTER_ARROW - OUT); }
int FoldButton::nameEnd() const { return getX() + nameStart() + ui::textWidth(font(), instrument::MODULE_NAMES[module]) + trackHead::NAME_PAD; }

void FoldButton::setAlone(bool isAlone)
{
	alone = isAlone;
	setInterceptsMouseClicks(!alone, false);
	repaint();
}

void FoldButton::setHeard(bool isHeard)
{
	if (std::exchange(heard, isHeard) != isHeard)
		repaint();
}

void FoldButton::frame(double)
{
	if (!isShowing())
		return;
	if (std::exchange(told, ui.modules.version()) != ui.modules.version())
		setTooltip((track == Track::Open ? "Fold the track of " : "Open the track of ") + juce::String(instrument::MODULE_NAMES[module]) + ": " + ui.modules.saidOf(module));
	const bool now = ui.view.module.load() == module;
	if (std::exchange(chosen, now) != now)
		repaint();
}

void FoldButton::paintButton(juce::Graphics &g, bool over, bool)
{
	const auto &p = ui::palette();
	const int middle = getHeight() / 2;
	if (!alone)
		IconLibrary::getInstance().draw(g, track == Track::Open ? ui::IconId::caretDown : ui::IconId::caretRight,
			juce::Rectangle<int>(trackHead::ARROW, trackHead::ARROW).withCentre({trackHead::LEFT - OUT + trackHead::ARROW / 2, middle}).toFloat(), juce::Colour(over ? p.warmWhite : p.mediumGrey));
	const juce::String name(instrument::MODULE_NAMES[module]);
	const juce::Rectangle<int> place(nameStart(), 0, ui::textWidth(font(), name), getHeight());
	const bool lit = !alone && ui.view.module.load() == module;
	if (lit)
	{
		g.setColour(ui::moduleColour(module));
		g.fillRoundedRectangle(place.withSizeKeepingCentre(place.getWidth() + 2 * trackHead::NAME_PAD, juce::jmin(MOST_NAME, getHeight())).toFloat(), CORNER);
		g.setColour(juce::Colour(p.obsidian));
	}
	else
		g.setColour(ui::moduleInk(module).withMultipliedAlpha(heard ? 1.0f : 0.5f));
	g.setFont(font());
	g.drawText(name, place, juce::Justification::centredLeft, false);
}
