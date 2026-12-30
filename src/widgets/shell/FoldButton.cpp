// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/shell/FoldButton.h"
#include "core/modules/ParameterRegistry.h"
#include "models/window/ui.hpp"
#include "style/IconLibrary.h"
#include "widgets/sequencer/tracks/TrackHead.hpp"

namespace
{
	constexpr float CORNER = 6.0f;
	constexpr ui::IconId LETTERS[] = {ui::IconId::trackAlpha, ui::IconId::trackBeta, ui::IconId::trackGamma, ui::IconId::trackDelta};
	static_assert(std::size(LETTERS) == instrument::NUM_MODULES);
	constexpr int LETTER = 18, INSET = 2;
	constexpr int MOST_NAME = 22, OUT = 4, AFTER_ARROW = 3; // px: the height of the colour under the name, how far the arrow stands out of the names, what is left after it
}

FoldButton::FoldButton(UiContext &context, int m, Track shown) : juce::Button(juce::String(instrument::ParameterRegistry::modulePrefix(m)) + "track_fold"), ui(context), module(m), track(shown)
{
	setWantsKeyboardFocus(false); // the track hears the shortcuts
	setMouseCursor(juce::MouseCursor::PointingHandCursor);
	ui.frames.add(this);
}

FoldButton::~FoldButton() { ui.frames.remove(this); }

int FoldButton::nameStart() const { return trackHead::LEFT + (alone ? 0 : trackHead::ARROW + INSET + AFTER_ARROW - OUT); }
int FoldButton::nameEnd() const { return getX() + nameStart() + LETTER + INSET; }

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
	const juce::Rectangle<int> place(nameStart(), 0, LETTER, getHeight());
	const bool lit = !alone && ui.view.module.load() == module;
	if (lit)
	{
		g.setColour(ui::moduleColour(module));
		g.fillRoundedRectangle(place.withSizeKeepingCentre(LETTER + 2 * INSET, juce::jmin(MOST_NAME, getHeight())).toFloat(), CORNER);
	}
	const auto ink = lit ? juce::Colour(p.obsidian) : ui::moduleInk(module).withMultipliedAlpha(heard ? 1.0f : 0.5f);
	IconLibrary::getInstance().draw(g, LETTERS[module], place.toFloat(), ink);
}
