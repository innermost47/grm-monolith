// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PadBoard.h"
#include "../PluginProcessor.h"

namespace { constexpr int GAP = 14; constexpr float PADS = 0.56f; } // of the width

PadBoard::PadBoard(UiContext &context, int module) : grid(context, module), map(context, module), settings(context, module)
{
	grid.takeStrokes = [&processor = context.processor, module] { return processor.takeStrokes(module); };
	grid.takeStrokes(); // those played before this view opened
	grid.onPress = map.onChoose = [this](int pad) { choose(pad); };
	addAndMakeVisible(grid);
	addAndMakeVisible(map);
	addAndMakeVisible(settings);
	choose(DrumKit(context, module).playing(DrumKit::keyOf(0)) - DrumKit::keyOf(0));
}

void PadBoard::choose(int pad)
{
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
}
