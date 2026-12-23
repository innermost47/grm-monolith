// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "TrackGlance.h"
#include <algorithm>
#include <cmath>
#include "../PluginProcessor.h"
#include "../core/ParameterRegistry.h"
#include "../models/ui.hpp"

namespace
{
	constexpr double EVERY = 0.1; // s, between two readings of what is written
	constexpr float NOTE = 4.0f, STROKE = 7.0f, EDGE = 6.0f, HEAD = 1.5f, CELL_EDGE = 4.0f, BETWEEN = 1.0f, LEAST_CELL = 6.0f, DOT = 2.5f, LEAST_DOT = 9.0f; // px
	constexpr int LEAST_SPAN = 12; // semitones from the bottom to the top, at the least
	constexpr float QUIET = 0.35f; // opacity of what is not heard now
}

TrackGlance::TrackGlance(UiContext &context, int m) : ui(context), module(m), data(context.processor.getSequencerData()), kit(context, m)
{
	setName(juce::String(instrument::ParameterRegistry::modulePrefix(m)) + "glance");
	setInterceptsMouseClicks(false, false);
	ui.frames.add(this);
	read();
}

TrackGlance::~TrackGlance() { ui.frames.remove(this); }

void TrackGlance::settle(std::vector<Mark> &read, const std::vector<int> &notes) const
{
	if (notes.empty())
		return;
	std::vector<int> rows(notes); // of a drum: one for each of its strokes
	std::sort(rows.begin(), rows.end());
	rows.erase(std::unique(rows.begin(), rows.end()), rows.end());
	const float middle = 0.5f * static_cast<float>(rows.front() + rows.back());
	const float span = static_cast<float>(std::max(LEAST_SPAN, rows.back() - rows.front()));
	for (std::size_t i = 0; i < read.size(); ++i)
	{
		const auto row = static_cast<float>(std::lower_bound(rows.begin(), rows.end(), notes[i]) - rows.begin());
		read[i].stroke = kit.plays();
		read[i].height = !read[i].stroke ? 0.5f + (static_cast<float>(notes[i]) - middle) / span : rows.size() > 1 ? row / static_cast<float>(rows.size() - 1) : 0.5f;
	}
}

void TrackGlance::readSteps(std::vector<Mark> &into) const
{
	const auto &steps = data.steps(module);
	const int count = data.trackGrid(module).count();
	std::vector<int> notes;
	for (int i = 0; i < count; ++i)
	{
		const auto &step = steps[static_cast<std::size_t>(i)];
		if (!step.gate.load())
			continue;
		int end = i + 1;
		if (step.hold.load()) // until something else is played
			while (end < count && !steps[static_cast<std::size_t>(end)].gate.load())
				++end;
		into.push_back({static_cast<float>(i) / static_cast<float>(count), static_cast<float>(end) / static_cast<float>(count), 0.0f, step.velocity.load()});
		notes.push_back(step.note.load());
	}
	settle(into, notes);
}

void TrackGlance::readPhrase(std::vector<Mark> &into) const
{
	const auto phrase = data.phrases.get(data.shown(module));
	if (phrase == nullptr || phrase->length <= 0.0)
		return;
	std::vector<int> notes;
	for (const auto &note : phrase->notes)
	{
		into.push_back({static_cast<float>(note.start / phrase->length), static_cast<float>(std::min(1.0, note.end() / phrase->length)), 0.0f, note.velocity});
		notes.push_back(note.note);
	}
	settle(into, notes);
}

void TrackGlance::read()
{
	const bool written = data.phrases.enabled(data.shown(module));
	const auto now = data.trackGrid(module);
	const auto phrase = written ? data.phrases.get(data.shown(module)) : nullptr;
	const double count = phrase != nullptr ? phrase->length / now.barQuarters() : now.barCount();
	const int cut = phrase != nullptr ? juce::jmax(1, static_cast<int>(std::ceil(count * now.numerator() - 1e-6))) : now.count();
	const bool sounds = data.tracks[static_cast<std::size_t>(module)].running.load() && data.isAudible(module);
	std::vector<Mark> notes;
	written ? readPhrase(notes) : readSteps(notes);
	if (notes == marks && count == bars && sounds == heard && cut == cells && now == grid)
		return;
	marks = std::move(notes);
	bars = count;
	cells = cut;
	grid = now;
	heard = sounds;
	repaint();
}

float TrackGlance::playhead() const
{
	const auto pattern = data.shown(module);
	if (!data.phrases.enabled(pattern))
	{
		const int step = data.hears(pattern) ? data.stepOf(module) : -1;
		return step >= 0 ? static_cast<float>(step) / static_cast<float>(data.trackGrid(module).count()) : -1.0f;
	}
	const auto phrase = data.phrases.get(pattern);
	const double now = data.hears(pattern) ? data.phrasePositions[static_cast<std::size_t>(module)].load() : -1.0;
	return now >= 0.0 && phrase != nullptr && phrase->length > 0.0 ? static_cast<float>(now / phrase->length) : -1.0f;
}

instrument::LoopFace TrackGlance::face() const
{
	const auto now = static_cast<double>(playhead());
	const int whole = juce::jmax(1, static_cast<int>(std::ceil(bars - 1e-6)));
	const double step = data.phrases.enabled(data.shown(module)) || cells < 1 ? 0.0 : 1.0 / cells; // a step that sounds is told whole, as on the open track
	return {whole, now >= 0.0 ? juce::jlimit(1, whole, static_cast<int>(now * bars + 1e-6) + 1) : 1, whole, 0.0, 1.0, now >= 0.0 ? now + step : -1.0};
}

juce::Rectangle<int> TrackGlance::around(float share) const { return {juce::roundToInt(share * static_cast<float>(getWidth())) - 2, 0, 5, getHeight()}; }

void TrackGlance::frame(double elapsed)
{
	if (!isShowing())
		return;
	waited += elapsed;
	if (waited >= EVERY)
	{
		waited = 0.0;
		read();
	}
	const float now = playhead();
	if (std::abs(now - at) * static_cast<float>(getWidth()) < 0.5f && (now < 0.0f) == (at < 0.0f))
		return;
	for (const float one : {std::exchange(at, now), now})
		if (one >= 0.0f)
			repaint(around(one));
}

// Written or not, its steps are there, as on the open track. Where they would be too thin, its beats.
void TrackGlance::paintCells(juce::Graphics &g) const
{
	const auto &p = ui::palette();
	const bool phrase = data.phrases.enabled(data.shown(module)), thin = !phrase && static_cast<float>(getWidth()) < LEAST_CELL * static_cast<float>(cells);
	const int each = thin ? juce::jmax(1, grid.division()) : 1;
	const auto area = getLocalBounds().toFloat().reduced(0.0f, CELL_EDGE);
	const float width = area.getWidth() / static_cast<float>(phrase ? bars * grid.numerator() : cells);
	for (int i = 0; i < cells; i += each)
	{
		const auto cell = area.withX(area.getX() + width * static_cast<float>(i)).withWidth(width * static_cast<float>(each)).getIntersection(area).reduced(BETWEEN, 0.0f);
		if (!g.clipRegionIntersects(cell.getSmallestIntegerContainer()))
			continue;
		const bool strong = (phrase || thin ? i / each : grid.groupOf(i)) % 2 == 0;
		g.setColour(juce::Colour(strong ? p.darkGrey : p.charcoalLight).withAlpha(0.75f));
		g.fillRoundedRectangle(cell, 3.0f);
		if (phrase || cell.getWidth() < LEAST_DOT || data.steps(module)[static_cast<std::size_t>(i)].gate.load())
			continue;
		g.setColour(juce::Colour(p.coolGrey).withAlpha(0.7f));
		g.fillEllipse(juce::Rectangle<float>(DOT, DOT).withCentre(cell.getCentre()));
	}
}

void TrackGlance::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	paintCells(g);
	const auto area = getLocalBounds().toFloat().reduced(0.0f, EDGE);
	const float width = area.getWidth();
	g.setColour(juce::Colour(p.mediumGrey).withAlpha(0.3f));
	for (int bar = 0; bar < bars; ++bar)
		g.fillRect(area.getX() + width * static_cast<float>(bar / bars), area.getY(), 1.0f, area.getHeight());
	const auto ink = ui::moduleColour(module).withMultipliedAlpha(heard ? 1.0f : QUIET);
	const bool phrase = data.phrases.enabled(data.shown(module));
	for (const auto &mark : marks)
	{
		const float size = mark.stroke ? STROKE : NOTE;
		const float y = area.getBottom() - size - mark.height * (area.getHeight() - size), x = area.getX() + mark.from * width + (mark.stroke && !phrase ? 0.5f * (width / static_cast<float>(cells) - size) : 0.0f); // in the middle of its step
		g.setColour(ink.withMultipliedAlpha(0.45f + 0.55f * mark.strength));
		g.fillRoundedRectangle(x, y, mark.stroke ? size : juce::jmax(size, (mark.to - mark.from) * width - 1.0f), size, 0.5f * size);
	}
	if (at >= 0.0f)
	{
		g.setColour(juce::Colour(p.warmWhite).withAlpha(0.85f));
		g.fillRect(juce::Rectangle<float>(HEAD, static_cast<float>(getHeight())).withCentre({at * width, 0.5f * static_cast<float>(getHeight())}));
	}
}
