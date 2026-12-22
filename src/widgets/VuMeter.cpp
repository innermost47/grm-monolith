// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "VuMeter.h"

#include <cmath>

using namespace ui;

VuMeter::VuMeter()
{
	setInterceptsMouseClicks(false, false);
}

void VuMeter::Side::take(float peak)
{
	const float db = peak > 1e-5f ? 20.0f * std::log10(peak) : -100.0f;
	const float norm = juce::jlimit(0.0f, 1.0f, (db - FLOOR_DB) / -FLOOR_DB);
	level = norm > level ? norm : level * RELEASE + norm * (1.0f - RELEASE);
	if (level >= held)
	{
		held = level;
		hold = PEAK_HOLD_FRAMES;
	}
	else if (hold > 0)
		--hold;
	else
		held *= PEAK_FALL;
}

std::pair<int, int> VuMeter::Side::drawn() const
{
	const int lit = level >= CLIP_FROM ? SEGMENTS + 1 : juce::jmin(SEGMENTS, (int)(level * (float)SEGMENTS) + 1);
	return {lit, held > 0.0f ? juce::jmin(SEGMENTS - 1, (int)(held * (float)SEGMENTS)) : -1};
}

void VuMeter::setPeaks(float l, float r)
{
	const auto before = std::pair(left.drawn(), right.drawn());
	left.take(l);
	right.take(r);
	if (std::pair(left.drawn(), right.drawn()) != before)
		repaint();
}

void VuMeter::paintSide(juce::Graphics& g, juce::Rectangle<float> area, const Side& side) const
{
	g.setColour(VU_CASE);
	g.fillRoundedRectangle(area, 2.0f);
	g.setColour(GRID);
	g.drawRoundedRectangle(area, 2.0f, 0.5f);
	auto inner = area.reduced(1.0f, 2.0f);
	// the clip light on top
	const auto clip = inner.removeFromTop(4.0f);
	g.setColour(side.level >= CLIP_FROM ? VU_RED : VU_RED.withAlpha(UNLIT_ALPHA));
	g.fillRoundedRectangle(clip, 1.0f);
	inner.removeFromTop(2.0f);
	const float segment = inner.getHeight() / (float)SEGMENTS;
	for (int i = 0; i < SEGMENTS; ++i)
	{
		const float from = (float)i / (float)SEGMENTS;
		const auto colour = from < ORANGE_FROM ? VU_GREEN : (from < RED_FROM ? VU_ORANGE : VU_RED);
		const juce::Rectangle<float> r(inner.getX(), inner.getBottom() - (float)(i + 1) * segment, inner.getWidth(), segment - 1.0f);
		g.setColour(side.level >= from ? colour : colour.withAlpha(UNLIT_ALPHA));
		g.fillRoundedRectangle(r, 1.0f);
	}
	if (side.held > 0.0f)
	{
		const int at = juce::jmin(SEGMENTS - 1, (int)(side.held * (float)SEGMENTS));
		g.setColour(VU_PEAK);
		g.fillRect(inner.getX(), inner.getBottom() - (float)(at + 1) * segment, inner.getWidth(), 2.0f);
	}
}

void VuMeter::paint(juce::Graphics& g)
{
	auto area = getLocalBounds().toFloat();
	const float gap = 2.0f, w = (area.getWidth() - gap) / 2.0f;
	paintSide(g, area.removeFromLeft(w), left);
	area.removeFromLeft(gap);
	paintSide(g, area, right);
}
