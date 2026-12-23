// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PhrasePainter.h"
#include <cmath>
#include "../core/GestureTargets.h"
#include "../core/Tuning.h"
#include "../models/ui.hpp"
#include "../style/BrushStroke.h"

using instrument::GestureTargets;
using instrument::Phrase;

namespace
{
	constexpr int BEND_LINES = 16;
	constexpr float MIN_LINE_SPACING = 7.0f;	// pixels under which a level of the grid is left out
	constexpr float SNAP_LINE = 0.16f, BEAT_LINE = 0.32f, BAR_LINE = 0.65f; // opacity
	constexpr float MIN_LABEL_ROW = 10.0f;
	constexpr float FINE = 1.2f, NIB = 1.7f;	// a curve in front is written with the brush, those behind are fine lines
	constexpr float FILL_ALPHA = 0.14f;
	constexpr float NOTE_ALPHA = 0.35f;			// of a silent note; the rest follows its velocity

	juce::Path curvePath(const ui::PhraseFrame &frame, const Phrase &phrase, int target)
	{
		const auto &points = phrase.curve(target);
		const bool held = GestureTargets::isSwitch(target);
		juce::Path path;
		const double from = std::max(0.0, frame.start), to = std::min(phrase.length, frame.end);
		if (points.empty() || to <= from)
			return path;
		float lastX = frame.x(from), lastY = frame.y(Phrase::valueAt(points, from, held));
		path.startNewSubPath(lastX, lastY);
		const auto line = [&](double time, float value)
		{
			const float x = frame.x(time), y = frame.y(value);
			if (std::abs(x - lastX) + std::abs(y - lastY) < 0.25f)
				return;
			if (held)
				path.lineTo(x, lastY);
			path.lineTo(x, y);
			lastX = x;
			lastY = y;
		};
		auto next = std::upper_bound(points.begin(), points.end(), from, [](double t, const auto &p) { return t < p.time; });
		for (;; ++next)
		{
			const double end = next == points.end() ? to : std::min(next->time, to);
			const double begin = next == points.begin() ? from : std::max(from, (next - 1)->time);
			if (!held && next != points.begin() && next != points.end() && (next - 1)->bend != 0.0f)
				for (int k = 1; k < BEND_LINES; ++k)
				{
					const double t = begin + (end - begin) * k / BEND_LINES;
					line(t, Phrase::valueAt(points, t, false));
				}
			if (next == points.end() || next->time >= to)
			{
				line(to, Phrase::valueAt(points, to, held));
				break;
			}
			line(next->time, next->value);
		}
		return path;
	}
}

void PhrasePainter::curve(juce::Graphics &g, const ui::PhraseFrame &frame, const Phrase &phrase, int target, juce::Colour colour, float thickness, bool filled)
{
	auto path = curvePath(frame, phrase, target);
	if (path.isEmpty())
		return;
	g.setColour(colour);
	if (thickness > FINE && !GestureTargets::isSwitch(target))
		g.fillPath(BrushStroke::along(path, NIB * thickness));
	else
		g.strokePath(path, juce::PathStrokeType(thickness, juce::PathStrokeType::curved));
	if (!filled)
		return;
	path.lineTo(path.getCurrentPosition().x, frame.area.getBottom());
	path.lineTo(frame.x(std::max(0.0, frame.start)), frame.area.getBottom());
	path.closeSubPath();
	g.setColour(colour.withMultipliedAlpha(FILL_ALPHA));
	g.fillPath(path);
}

void PhrasePainter::notes(juce::Graphics &g, const ui::PhraseFrame &frame, const Phrase &phrase, juce::Colour colour, bool labels)
{
	const ui::Palette &palette = ui::palette();
	for (const auto &n : phrase.notes)
	{
		const auto whole = frame.bounds(n);
		if (!whole.intersects(frame.area))
			continue;
		const auto box = whole.withLeft(std::max(whole.getX(), frame.area.getX())).withRight(std::min(whole.getRight(), frame.area.getRight()))
							 .reduced(0.5f, frame.rowHeight() > 4.0f ? 0.5f : 0.0f);
		g.setColour(colour.withMultipliedAlpha(NOTE_ALPHA + (1.0f - NOTE_ALPHA) * n.velocity));
		g.fillPath(BrushStroke::line({box.getX(), box.getCentreY()}, {box.getX() + std::max(1.5f, box.getWidth()), box.getCentreY()}, box.getHeight()));
		if (labels && frame.rowHeight() >= MIN_LABEL_ROW && box.getWidth() > 20.0f)
		{
			g.setColour(juce::Colour(palette.obsidian));
			g.setFont(juce::FontOptions(std::min(frame.rowHeight(), 9.0f), juce::Font::bold));
			g.drawText(juce::String(instrument::Tuning::noteName(n.note)), box.withTrimmedLeft(4.0f), juce::Justification::centredLeft, false);
		}
	}
}

void PhrasePainter::grid(juce::Graphics &g, const ui::PhraseFrame &frame, const instrument::SequencerGrid &grid, double snap)
{
	const ui::Palette &palette = ui::palette();
	const double bar = grid.barQuarters(), beat = 4.0 / grid.denominator();
	const auto lines = [&](double step, float alpha)
	{
		if (step <= 0.0 || frame.area.getWidth() * step / (frame.end - frame.start) < MIN_LINE_SPACING)
			return false;
		g.setColour(juce::Colour(palette.steelGrey).withAlpha(alpha));
		for (double k = std::ceil(frame.start / step); k * step <= frame.end; k += 1.0)
			g.fillRect(frame.x(k * step), frame.area.getY(), 1.0f, frame.area.getHeight());
		return true;
	};
	lines(snap, SNAP_LINE);
	lines(beat, BEAT_LINE);
	double group = bar;
	while (!lines(group, BAR_LINE))
		group *= 4.0;
}

juce::String PhrasePainter::position(double quarters, const instrument::SequencerGrid &grid)
{
	const double bar = grid.barQuarters(), beat = 4.0 / grid.denominator();
	const double q = quarters + 1e-6;
	const auto bars = static_cast<long long>(std::floor(q / bar));
	const double inBar = q - static_cast<double>(bars) * bar;
	const auto beats = static_cast<int>(inBar / beat);
	const int hundredths = static_cast<int>(100.0 * (inBar / beat - beats));
	return juce::String(bars + 1) + "." + juce::String(beats + 1) + (hundredths > 0 ? "." + juce::String(hundredths).paddedLeft('0', 2) : juce::String());
}
