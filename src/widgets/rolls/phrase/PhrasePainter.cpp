// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/rolls/phrase/PhrasePainter.h"
#include <cmath>
#include "core/gestures/GestureTargets.h"
#include "core/rolls/NoteTraits.h"
#include "core/rolls/PhraseLine.h"
#include "core/sequencer/Quantizer.h"
#include "core/tuning/Tuning.h"
#include "models/window/ui.hpp"
#include "style/BrushStroke.h"
#include "style/TuningTint.h"
#include "widgets/keys/tuning/TuningShifts.h"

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
	constexpr float FAINTEST = 0.2f, THINNEST = 0.4f; // opacity of a note that has died away, share of its row of one that is barely played
	constexpr float PALE = 0.3f;				// how far towards white the hardest stroke goes
	constexpr float LOOK_EVERY = 6.0f;			// px, between two moments of a note that moves
	constexpr int FADING = 9, MOST_MOMENTS = 160; // moments of a note that only fades, and of any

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

void PhrasePainter::notes(juce::Graphics &g, const ui::PhraseFrame &frame, const Phrase &phrase, const instrument::NoteVoice &voice, juce::Colour colour, bool labels)
{
	if (phrase.ensemble)
		return notes(g, frame, phrase.voices(), voice, colour, labels);
	const ui::Palette &palette = ui::palette();
	const bool moves = instrument::NoteTraits::moves(phrase, voice);
	juce::Graphics::ScopedSaveState saved(g);
	g.reduceClipRegion(frame.area.getSmallestIntegerContainer());
	if (voice.breathes)
		for (const auto &breath : phrase.breaths)
			if (breath.end() > frame.start && breath.start < frame.end)
				g.excludeClipRegion(frame.area.expanded(0.0f, 2.0f).withLeft(frame.x(breath.start)).withRight(std::max(frame.x(breath.start) + 1.0f, frame.x(breath.end()))).toNearestInt());
	const auto &tune = voice.rest[instrument::LfoPitch];
	const double knob = tune ? GestureTargets::value(instrument::LfoPitch, *tune) : 0.0;
	for (const auto &n : phrase.notes)
	{
		const auto whole = frame.bounds(n);
		if (n.start >= frame.end || n.end() <= frame.start || (!moves && !whole.intersects(frame.area)))
			continue;
		const auto box = whole.withLeft(std::max(whole.getX(), frame.area.getX())).withRight(std::min(whole.getRight(), frame.area.getRight()))
							 .reduced(0.5f, frame.rowHeight() > 4.0f ? 0.5f : 0.0f);
		const float width = std::max(1.5f, box.getWidth());
		const int count = moves ? juce::jlimit(2, MOST_MOMENTS, juce::roundToInt(width / LOOK_EVERY)) : FADING;
		const auto moments = instrument::NoteTraits::along(phrase, n, voice, std::max(n.start, frame.time(box.getX())), std::min(n.end(), frame.time(box.getRight())), count);
		std::vector<juce::Point<float>> centres;
		std::vector<float> widths;
		for (std::size_t i = 0; i < moments.size(); ++i)
		{
			centres.emplace_back(box.getX() + width * static_cast<float>(i) / static_cast<float>(moments.size() - 1), box.getCentreY() - moments[i].semitones * frame.rowHeight());
			widths.push_back(box.getHeight() * (THINNEST + (1.0f - THINNEST) * moments[i].drive));
		}
		using Brush = instrument::PhraseNote::Brush;
		const auto stroke = n.companion ? juce::Colour(palette.goldLight).withMultipliedAlpha(0.55f)
			: n.brush == Brush::Legato ? juce::Colour(palette.cyan) : n.brush == Brush::Staccato ? juce::Colour(palette.amber) : colour;
		if (!n.contour.empty())
		{
			// Include every bend and both edges of each stair, even at low horizontal zoom.
			std::vector<juce::Point<float>> path;
			std::vector<float> thickness;
			const auto add = [&](float x, float y, float weight)
			{
				path.emplace_back(x, y);
				thickness.push_back(weight);
			};
			std::size_t next = 0;
			for (std::size_t i = 0; i < centres.size(); ++i)
			{
				while (next < n.contour.size())
				{
					const double time = n.start + n.contour[next].time * n.span();
					const float x = frame.x(time);
					if (x > centres[i].x)
						break;
					++next;
					if (x <= box.getX() || x >= box.getRight())
						continue;
					const auto y = [&](double t)
					{
						const double pitch = tune ? instrument::PhraseLine::pitchAt(phrase, n, t, knob) : n.note + n.offset(t);
						return box.getCentreY() - static_cast<float>(pitch - n.note) * frame.rowHeight();
					};
					if (n.brush == Brush::Legato)
						add(x, y(time - 1e-8), widths[i]);
					add(x, y(time), widths[i]);
				}
				add(centres[i].x, centres[i].y, widths[i]);
			}
			centres.swap(path);
			widths.swap(thickness);
		}
		const auto ink = [&](const instrument::NoteMoment &m)
		{
			return stroke.interpolatedWith(juce::Colour(palette.warmWhite).withAlpha(colour.getFloatAlpha()), PALE * m.hardness).withMultipliedAlpha(FAINTEST + (1.0f - FAINTEST) * m.level);
		};
		juce::ColourGradient fading(ink(moments.front()), box.getX(), 0.0f, ink(moments.back()), box.getX() + width, 0.0f, false);
		const auto every = std::max<std::size_t>(1, moments.size() / FADING);
		for (std::size_t i = every; i + every < moments.size(); i += every)
			fading.addColour(static_cast<double>(i) / static_cast<double>(moments.size() - 1), ink(moments[i]));
		const auto ribbon = BrushStroke::ribbon(centres, widths);
		const double audible = phrase.audibleFrom(n, [&](int key) { return voice.group(key); });
		if (audible > n.start)
		{
			g.setColour(juce::Colour(palette.coolGrey).withAlpha(0.52f));
			g.fillPath(ribbon);
		}
		if (audible < n.end())
		{
			juce::Graphics::ScopedSaveState part(g);
			if (audible > n.start)
				g.reduceClipRegion(frame.area.withLeft(frame.x(audible)).toNearestInt());
			g.setGradientFill(fading);
			g.fillPath(ribbon);
			if (const float shift = TuningShifts::at(voice.tuned, n.note); TuningTint::shows(shift))
			{
				if (moves || !n.contour.empty())
					TuningTint::edge(g, centres, widths, shift, colour.getFloatAlpha());
				else
					TuningTint::wash(g, ribbon, box, shift, colour.getFloatAlpha());
			}
		}
		if (labels && frame.rowHeight() >= MIN_LABEL_ROW && box.getWidth() > 20.0f)
		{
			g.setColour(juce::Colour(palette.obsidian));
			g.setFont(juce::FontOptions(std::min(frame.rowHeight(), 9.0f), juce::Font::bold));
			g.drawText(juce::String(instrument::Tuning::noteName(n.note)), box.withCentre({box.getCentreX(), centres.front().y}).withTrimmedLeft(4.0f), juce::Justification::centredLeft, false);
		}
	}
}

void PhrasePainter::played(juce::Graphics &g, const ui::PhraseFrame &frame, const Phrase &phrase, juce::Colour colour)
{
	g.setColour(colour);
	for (const auto &n : phrase.notes)
	{
		if (n.drift == 0.0)
			continue;
		const auto row = frame.bounds(n);
		const float hand = frame.x(n.start + n.drift), grid = frame.x(instrument::Quantizer::turned(phrase, n) ? phrase.loopEnd : n.start);
		const auto way = juce::Rectangle<float>::leftTopRightBottom(std::min(hand, grid), row.getCentreY() - 0.5f, std::max(hand, grid), row.getCentreY() + 0.5f);
		const auto mark = juce::Rectangle<float>(hand - 0.75f, row.getY(), 1.5f, row.getHeight()).reduced(0.0f, 0.18f * row.getHeight());
		for (const auto &part : {way, mark})
			if (const auto seen = part.getIntersection(frame.area); !seen.isEmpty())
				g.fillRect(seen);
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
