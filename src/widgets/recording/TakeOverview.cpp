// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/recording/TakeOverview.h"

TakeOverview::TakeOverview(instrument::TakeSession &session) : take(session)
{
	setName("Whole take");
	setTitle("Whole take");
	setTooltip("The whole take. Drag what is in sight along it.");
	setMouseCursor(juce::MouseCursor::PointingHandCursor);
}

TakeInk::Frames TakeOverview::frames() const { return {0, juce::jmax<std::int64_t>(1, take.edit().length()), static_cast<float>(juce::jmax(1, getWidth()))}; }

void TakeOverview::follow()
{
	const int now = juce::roundToInt(frames().x(take.playhead()));
	if (now == drawn)
		return;
	for (const int x : {std::exchange(drawn, now), now})
		repaint(x - 2, 0, 5, getHeight());
}

void TakeOverview::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	const auto area = getLocalBounds().toFloat();
	g.setColour(juce::Colour(p.obsidian));
	g.fillRoundedRectangle(area, 8.0f);
	const auto to = frames();
	TakeInk::draw(g, take, to, -1, area.reduced(0.0f, 3.0f), 0.65f);
	const auto &sight = take.sight();
	const auto seen = juce::Rectangle<float>::leftTopRightBottom(to.x(sight.from), 0.0f, to.x(sight.to), area.getBottom()).reduced(0.75f);
	g.setColour(juce::Colour(p.gold).withAlpha(0.18f));
	g.fillRoundedRectangle(seen, 6.0f);
	g.setColour(juce::Colour(p.gold));
	g.drawRoundedRectangle(seen, 6.0f, 1.5f);
	g.setColour(juce::Colour(p.warmWhite));
	g.fillRect(juce::jlimit(0.0f, area.getRight() - 1.5f, to.x(take.playhead()) - 0.75f), 0.0f, 1.5f, area.getBottom());
}

void TakeOverview::mouseDown(const juce::MouseEvent &e)
{
	const auto at = frames().at(e.position.x);
	const auto &sight = take.sight();
	held = at >= sight.from && at < sight.to ? at - sight.from : sight.span() / 2; // elsewhere, the view comes under the hand
	mouseDrag(e);
}

void TakeOverview::mouseDrag(const juce::MouseEvent &e) { take.look(frames().at(e.position.x) - held, take.sight().span()); }

void TakeOverview::mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &wheel)
{
	if (e.mods.isCommandDown() || e.mods.isCtrlDown())
		take.zoom(std::exp2(-2.0 * wheel.deltaY), frames().at(e.position.x));
	else
		take.look(take.sight().from - static_cast<std::int64_t>((wheel.deltaX + wheel.deltaY) * static_cast<double>(take.sight().span())), take.sight().span());
}
