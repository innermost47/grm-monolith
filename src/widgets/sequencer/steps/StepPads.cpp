// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/sequencer/steps/StepPads.h"
#include "core/tuning/Tuning.h"

namespace { constexpr int WIDTH = 372, PADS = 236, LINE = 26, BUILT = 74, GAP = 6; } // px

StepPads::StepPads(UiContext &context, int module, int pad) : ui(context), grid(context, module), knobs(context, module), echo(grid.getKit())
{
	setName("Step pads");
	const auto heard = [this] { return ui.view.notesHeard.load(); };
	grid.isHeard = heard;
	grid.onPress = [this](int pressed)
	{
		choose(pressed);
		if (onPick)
			onPick(pressed);
	};
	echo.onStrike = [this](int struck) { grid.sound(struck); };
	built.setTooltip("This pad plays the stroke the drum was built with");
	built.onClick = [this] { knobs.rebuild(); };
	addAndMakeVisible(grid);
	addAndMakeVisible(knobs);
	addAndMakeVisible(built);
	choose(pad);
	setSize(WIDTH, PADS + LINE + PadKnobs::HEIGHT + 3 * GAP);
	ui.frames.add(this);
}

StepPads::~StepPads() { ui.frames.remove(this); }

void StepPads::frame(double elapsed) { echo.frame(elapsed, isShowing() && ui.view.notesHeard.load()); }

void StepPads::choose(int pad)
{
	chosen = pad;
	grid.choose(pad);
	knobs.show(pad);
	echo.follow(pad);
	repaint();
}

void StepPads::paint(juce::Graphics &g)
{
	const ui::Typography type;
	const auto name = "Pad " + juce::String(instrument::Tuning::noteName(instrument::DrumKit::keyOf(chosen)));
	const juce::Font bold(juce::FontOptions(type.regular, juce::Font::bold));
	auto line = title;
	g.setFont(bold);
	g.setColour(juce::Colour(ui::palette().warmWhite));
	g.drawText(name, line.removeFromLeft(juce::GlyphArrangement::getStringWidthInt(bold, name) + GAP), juce::Justification::centredLeft);
	g.setFont(juce::FontOptions(type.regular));
	g.setColour(juce::Colour(ui::palette().mediumGrey));
	g.drawFittedText("on every step that plays it", line, juce::Justification::centredLeft, 1, 0.8f);
}

void StepPads::resized()
{
	auto area = getLocalBounds();
	grid.setBounds(area.removeFromTop(PADS));
	area.removeFromTop(GAP);
	auto line = area.removeFromTop(LINE).reduced(GAP, 0);
	built.setBounds(line.removeFromRight(BUILT));
	title = line;
	area.removeFromTop(GAP);
	knobs.setBounds(area.removeFromTop(PadKnobs::HEIGHT));
}
