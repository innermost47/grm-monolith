// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PadBoard.h"
#include "../PluginProcessor.h"

namespace
{
	constexpr int GAP = 14, LEAST_MAP = 40; // px, the head can no longer be read below
	constexpr float PADS = 0.56f; // of the width
	constexpr double SETTLE = 0.08, SPACING = 0.18; // s: for the drum to be solved again, and between two strokes under a turning hand
}

PadBoard::PadBoard(UiContext &context, int module) : ui(context), kit(context, module), grid(context, module), map(context, module), settings(context, module)
{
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

// Another sound or another drum is not a change of this pad: it stays silent.
void PadBoard::frame(double elapsed)
{
	const auto now = kit.signature(chosen), rest = kit.signatureBut(chosen);
	const bool changed = std::exchange(own, now) != now, elsewhere = std::exchange(others, rest) != rest;
	since += elapsed;
	if (elsewhere || !isShowing() || !ui.view.padsHeard.load())
		settling = 0.0;
	else if (changed && settling <= 0.0)
		settling = SETTLE;
	if (settling <= 0.0 || (settling -= elapsed) > 0.0)
		return;
	if (since < SPACING)
		settling = SPACING - since;
	else
	{
		grid.sound(chosen);
		since = 0.0;
	}
}

void PadBoard::choose(int pad)
{
	chosen = pad;
	own = kit.signature(pad);
	others = kit.signatureBut(pad);
	settling = 0.0;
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
