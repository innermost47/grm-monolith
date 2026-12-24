// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PadBoard.h"
#include "../PluginProcessor.h"

namespace
{
	constexpr int GAP = 14, LEAST_MAP = 40; // px, the head can no longer be read below
	constexpr float PADS = 0.56f; // of the width
}

PadBoard::PadBoard(UiContext &context, int module) : ui(context), kit(context, module), grid(context, module), map(context, module), settings(context, module), echo(kit)
{
	echo.onStrike = [this](int pad) { grid.sound(pad); };
	grid.takeStrokes = [&processor = context.processor, module] { return processor.takeStrokes(module); };
	grid.takeStrokes(); // those played before this view opened
	grid.isHeard = [this] { return ui.view.padsHeard.load(); };
	grid.onPress = [this](int pad) { choose(pad); };
	map.onChoose = [this](int pad)
	{
		choose(pad);
		if (ui.view.padsHeard.load())
			grid.sound(pad);
	};
	addAndMakeVisible(grid);
	addAndMakeVisible(map);
	addAndMakeVisible(settings);
	choose(DrumKit(context, module).playing(DrumKit::keyOf(0)) - DrumKit::keyOf(0));
	ui.frames.add(this);
}

PadBoard::~PadBoard() { ui.frames.remove(this); }

void PadBoard::frame(double elapsed) { echo.frame(elapsed, isShowing() && ui.view.padsHeard.load()); }

void PadBoard::choose(int pad)
{
	echo.follow(pad);
	grid.choose(pad);
	map.choose(pad);
	settings.show(pad);
}

void PadBoard::resized()
{
	auto area = getLocalBounds();
	const int width = area.getWidth();
	grid.setBounds(area.removeFromLeft(juce::roundToInt(PADS * static_cast<float>(width))));
	area.removeFromLeft(GAP);
	settings.setBounds(area.removeFromBottom(PadSettings::HEIGHT));
	map.setBounds(area);
	map.setVisible(area.getHeight() >= LEAST_MAP);
}
