// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/rolls/LaneDrone.h"
#include <algorithm>
#include <cmath>
#include "PluginProcessor.h"
#include "core/modules/ParameterRegistry.h"
#include "core/tuning/Tuning.h"
#include "models/window/ui.hpp"
#include "widgets/bodies/Swing.h"

namespace
{
	constexpr float COLUMN = 2.0f, SPEED = 60.0f; // px, px/s
	constexpr std::size_t KEPT = 2048;			  // columns, 34 s
	constexpr float NAMES = 32.0f, END = 12.0f;	  // px: the notes at the left, the drops at the right
	constexpr float WRITTEN_FROM = 14.0f;		  // px of a string: with less, its note is not written
	constexpr float REST = 0.6f, WIDEST = 0.46f;  // px of a string at rest, share of its room when it is loudest: half of its width
	constexpr float DROP = 1.6f;				  // px more than its ribbon
	constexpr float OLDEST = 0.12f;				  // opacity of what leaves
}

LaneDrone::LaneDrone(UiContext &context, int m) : ui(context), module(m), past(KEPT)
{
	setName(juce::String(instrument::ParameterRegistry::modulePrefix(module)) + "drone");
	setInterceptsMouseClicks(false, false);
	ui.frames.add(this);
}

LaneDrone::~LaneDrone() { ui.frames.remove(this); }

int LaneDrone::columns() const { return juce::jlimit(2, static_cast<int>(past.size()), static_cast<int>((static_cast<float>(getWidth()) - END) / COLUMN) + 1); }

void LaneDrone::frame(double elapsed)
{
	if (!moving && !ui.modules.of(module).playsItself())
		return;
	const auto &heard = ui.light[module].strings.played;
	const float peak = juce::jmax(ui.processor.getModulePeakL(module), ui.processor.getModulePeakR(module));
	for (std::size_t s = 0; s < now.size(); ++s)
	{
		now[s] = Swing::follow(now[s], peak * std::sqrt(heard[s].power), elapsed);
		most[s] = juce::jmax(most[s], now[s]);
		moving |= now[s] > 0.0f;
	}
	due += elapsed * SPEED / COLUMN;
	if (due < 1.0 || !moving)
		return;
	const auto passed = juce::jmin(past.size(), static_cast<std::size_t>(due));
	for (std::size_t i = 0; i < passed; ++i)
	{
		head = (head + 1) % past.size();
		past[head] = most;
	}
	due -= std::floor(due);
	most = now;
	moving = std::any_of(past.begin(), past.end(), [](const auto &levels) { return levels != Levels{}; }); // once they are all still, nothing is drawn again
	repaint();
}

float LaneDrone::line(int string) const { return static_cast<float>(getHeight()) * (static_cast<float>(STRINGS - 1 - string) + 0.5f) / STRINGS; }

juce::Path LaneDrone::ribbon(int string) const
{
	const float right = static_cast<float>(getWidth()) - END, middle = line(string), room = static_cast<float>(getHeight()) / STRINGS;
	const int count = columns();
	const auto half = [&](int back) { return REST + WIDEST * room * past[(head + past.size() - static_cast<std::size_t>(back)) % past.size()][static_cast<std::size_t>(string)]; };
	juce::Path path;
	path.preallocateSpace(6 * count + 8);
	path.startNewSubPath(right, middle - half(0));
	for (int i = 1; i < count; ++i)
		path.lineTo(right - COLUMN * static_cast<float>(i), middle - half(i));
	for (int i = count - 1; i >= 0; --i)
		path.lineTo(right - COLUMN * static_cast<float>(i), middle + half(i));
	path.closeSubPath();
	return path;
}

void LaneDrone::paint(juce::Graphics &g)
{
	const auto ink = ui::moduleColour(module);
	const float right = static_cast<float>(getWidth()) - END, room = static_cast<float>(getHeight()) / STRINGS;
	g.setFont(juce::FontOptions(ui::Typography{}.small, juce::Font::bold));
	for (int s = 0; s < STRINGS; ++s)
	{
		const float middle = line(s), sounds = now[static_cast<std::size_t>(s)];
		g.setGradientFill(juce::ColourGradient::horizontal(ink.withAlpha(OLDEST), room < WRITTEN_FROM ? 0.0f : NAMES, ink, right));
		g.fillPath(ribbon(s));
		const float drop = juce::jmin(END, DROP + REST + WIDEST * room * sounds);
		g.setColour(ink.brighter(0.5f * sounds));
		g.fillEllipse(juce::Rectangle<float>(2.0f * drop, 2.0f * drop).withCentre({right, middle}));
		if (room < WRITTEN_FROM)
			continue;
		g.setColour(juce::Colour(ui::palette().mediumGrey).interpolatedWith(juce::Colour(ui::palette().warmWhite), sounds));
		g.drawText(juce::String(instrument::Tuning::noteName(instrument::courses::TANPURA_KEYS[s])), juce::Rectangle<float>(0.0f, middle - 8.0f, NAMES - 6.0f, 16.0f), juce::Justification::centredRight);
	}
}
