// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/mix/LoadView.h"
#include "PluginProcessor.h"
#include "core/projects/Identity.hpp"
#include "style/TextWidth.h"

namespace
{
	constexpr double REFRESH_SECONDS = 0.25; // a figure one can read
	constexpr int MOST_LATE = 999, MOST_SHARE = 999, SIDES = 11, BETWEEN = 12; // px
	juce::Font font() { return juce::FontOptions(ui::Typography{}.info); }
	juce::String shareText(double share) { return "CPU " + juce::String(juce::jmin(MOST_SHARE, juce::roundToInt(100.0 * share))) + "%"; }
	juce::String lateText(int late) { return late > MOST_LATE ? juce::String(MOST_LATE) + "+ xruns" : juce::String(late) + (late == 1 ? " xrun" : " xruns"); }
}

int LoadView::width()
{
	return ui::textWidth(font(), shareText(MOST_SHARE)) + BETWEEN + ui::textWidth(font(), lateText(MOST_LATE + 1)) + 2 * SIDES;
}

LoadView::LoadView(UiContext &context) : ui(context)
{
	setName("Load");
	setTooltip(juce::String("The share of the time ") + instrument::identity::NAME + " takes to make the sound, and the " + juce::String(ui.processor.isHostDriven()
		? "blocks that took longer than they last. The host alone knows the Xruns of the audio driver. A click counts again."
		: "Xruns of the audio driver. A click counts again."));
	ui.frames.add(this);
}

LoadView::~LoadView() { ui.frames.remove(this); }

void LoadView::frame(double elapsed)
{
	age += elapsed;
	if (age < REFRESH_SECONDS)
		return;
	age = 0.0;
	const auto now = ui.processor.loadGauge().read();
	if (juce::roundToInt(100.0 * now.share) == juce::roundToInt(100.0 * shown.share) && now.late == shown.late)
		return;
	shown = now;
	repaint();
}

void LoadView::mouseDown(const juce::MouseEvent &)
{
	ui.processor.loadGauge().forget();
	age = REFRESH_SECONDS;
}

void LoadView::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	auto area = getLocalBounds().toFloat();
	ui::drawPanelFrame(g, area);
	area.reduce(SIDES, 5.0f);
	const bool heavy = shown.share >= HEAVY;
	auto bar = area.removeFromBottom(4.0f);
	const auto line = [&](const juce::String &text, juce::Justification side, bool alarm)
	{
		g.setColour(juce::Colour(alarm ? p.terracottaLight : p.warmWhite));
		g.drawText(text, area, side);
	};
	g.setFont(font());
	line(shareText(shown.share), juce::Justification::centredLeft, heavy);
	line(lateText(shown.late), juce::Justification::centredRight, shown.late > 0);
	g.setColour(juce::Colour(p.obsidian));
	g.fillRoundedRectangle(bar, 2.0f);
	g.setColour(juce::Colour(heavy ? p.terracottaLight : p.gold));
	g.fillRoundedRectangle(bar.withWidth(bar.getWidth() * static_cast<float>(juce::jlimit(0.0, 1.0, shown.share))), 2.0f);
}
