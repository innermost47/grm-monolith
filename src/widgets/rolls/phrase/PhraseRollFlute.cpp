// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// What the notes show and take when they are those of a flute: its fingers, its harmonics, its breath.
#include "widgets/rolls/phrase/PhraseRoll.h"
#include "core/tuning/Tuning.h"
#include "core/winds/BreathBrush.h"
#include "models/window/ui.hpp"

using instrument::BreathBrush;
using instrument::BreathMark;
using instrument::Phrase;
using instrument::PhraseNote;

namespace
{
	constexpr float USUAL_DEPTH = 0.06f, DEEPEST = 0.3f, DEPTH_PIXELS = 400.0f; // of the travel of the breath; px for all of it
	constexpr double TIED = 1e-6;												// quarters between two notes on one breath
	constexpr float DOT = 2.3f, DOT_GAP = 7.0f, DOT_FROM = 6.0f, DOT_OVER = 3.0f; // px
	constexpr float LINE = 0.4f, ROW = 0.09f, LEAP = 0.34f, OUT = 0.55f, NUMBER = 0.85f; // opacity
	constexpr float NAMED_ROW = 9.0f;											// px, the least for a word in it
}

void PhraseRoll::setFlute(bool roll, const instrument::FluteFingers &fingers, double rate)
{
	const auto wanted = roll ? fingers : instrument::FluteFingers{};
	const int width = fluteTools.width();
	vibratoRate = rate;
	fluteTools.refresh(roll, wanted, sheet.isLocked(instrument::BREATH_LANE));
	if (fluteTools.width() != width)
		resized();
	if (wanted == flute && fluteTools.folds() == frame.folds())
		return;
	flute = wanted;
	foldRows();
}

void PhraseRoll::foldRows()
{
	const bool was = frame.folds();
	const int from = frame.foldFrom, span = frame.foldSpan;
	frame.foldFrom = fluteTools.folds() ? flute.first() : 0;
	frame.foldSpan = fluteTools.folds() ? flute.stage() : 0;
	if (was != frame.folds() || from != frame.foldFrom || span != frame.foldSpan)
		fitPitch();
	repaint();
}

int PhraseRoll::fingered(int key, int semitones) const
{
	if (!flute.natural || semitones == 0)
		return key + semitones;
	const int aimed = flute.keyOf(flute.harmonicOf(std::max(flute.first(), key + semitones)));
	if (aimed != key && (aimed > key) == (semitones > 0))
		return aimed;
	return std::abs(semitones) > 1 ? key : flute.keyOf(std::max(1, flute.harmonicOf(key) + (semitones > 0 ? flute.step() : -flute.step()))); // an arrow always goes to the next one
}

// Where there are notes under the hand, those that follow each other taken as one.
void PhraseRoll::breathe(const juce::MouseEvent &e, bool click)
{
	double from = sheet.snapped(grabTime, e.mods), to = sheet.snapped(frame.time(e.position.x), e.mods);
	if (from > to)
		std::swap(from, to);
	std::vector<BreathMark> spans;
	if (click)
	{
		if (const auto under = noteAt(before, grab))
			spans.push_back({before.notes[*under].start, before.notes[*under].length});
	}
	else
		for (const auto &n : before.notes)
		{
			const double start = std::max(from, n.start), end = std::min(to, n.end());
			if (end - start < instrument::PHRASE_MIN_NOTE)
				continue;
			if (!spans.empty() && start <= spans.back().end() + TIED)
				spans.back().length = std::max(spans.back().end(), end) - spans.back().start;
			else
				spans.push_back({start, end - start});
		}
	auto p = before;
	const bool climbs = fluteTools.brush() == FluteTools::Brush::Climb;
	const float depth = click ? USUAL_DEPTH : juce::jlimit(0.0f, DEEPEST, USUAL_DEPTH + (grab.y - e.position.y) / DEPTH_PIXELS);
	for (const auto &span : spans)
	{
		PhraseNote note;
		note.start = span.start;
		note.length = span.length;
		if (!climbs)
			BreathBrush::vibrato(p, span.start, span.end(), depth, vibratoRate, sheet.getVoice().secondsPerQuarter, flute.stopped);
		else if (click && !BreathBrush::climbed(before, note, flute.stopped).empty()) // a second click brings it down
			BreathBrush::calm(p, span.start, span.end());
		else
			BreathBrush::climb(p, span.start, span.end(), flute.stopped);
	}
	sheet.publish(std::move(p), PhraseSheet::Touched::Curves);
	if (!spans.empty() && onBreath)
		onBreath();
}

juce::String PhraseRoll::fingersOf(int key) const
{
	if (!flute.there)
		return {};
	if (flute.natural)
		return "   harmonic " + juce::String(flute.harmonicOf(key)) + " of the pipe";
	if (!flute.holes)
		return {};
	const int stage = flute.stageOf(key);
	if (stage < 0)
		return "   lower than the pipe goes";
	return stage == 0 ? juce::String() : "   fingers of " + juce::String(instrument::Tuning::noteName(flute.fingering(key))) + ", the breath " + juce::String(stage) + (flute.stopped ? (stage == 1 ? " twelfth" : " twelfths") : (stage == 1 ? " octave" : " octaves")) + " higher";
}

void PhraseRoll::paintHarmonics(juce::Graphics &g) const
{
	if (!flute.natural)
		return;
	const juce::Colour gold(ui::palette().goldLight);
	g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
	for (int harmonic = 1, last = -1; flute.keyOf(harmonic) <= frame.highest(); harmonic += flute.step())
	{
		const int key = flute.keyOf(harmonic);
		const auto row = frame.row(key).getIntersection(frame.area);
		if (key < frame.lowest() || row.isEmpty())
			continue;
		g.setColour(gold.withAlpha(ROW));
		g.fillRect(row);
		g.setColour(gold.withAlpha(LINE));
		g.fillRect(row.withSizeKeepingCentre(row.getWidth(), 1.0f));
		if (std::exchange(last, key) != key && row.getHeight() >= NAMED_ROW)
		{
			g.setColour(gold.withAlpha(NUMBER));
			g.drawText(juce::String(harmonic), row.withTrimmedRight(4.0f), juce::Justification::centredRight, false);
		}
	}
}

void PhraseRoll::paintStages(juce::Graphics &g) const
{
	if (!flute.there)
		return;
	const auto &p = sheet.drawn();
	const auto &palette = ui::palette();
	juce::Graphics::ScopedSaveState save(g);
	g.reduceClipRegion(frame.area.toNearestInt());
	const auto dots = [&](float x, float y, int count)
	{
		for (int i = 0; i < count; ++i)
			g.fillEllipse(x + DOT_GAP * static_cast<float>(i) - DOT, y - DOT, 2.0f * DOT, 2.0f * DOT);
	};
	for (const auto &n : p.notes)
	{
		if (n.end() <= frame.start || n.start >= frame.end)
			continue;
		const auto box = frame.bounds(n);
		const int stage = flute.natural ? 0 : flute.stageOf(n.note);
		const auto over = box.getY() - DOT_OVER;
		if (flute.holes && stage < 0)
		{
			g.setColour(juce::Colour(palette.ember).withAlpha(OUT));
			g.drawRoundedRectangle(box.reduced(0.5f), 3.0f, 1.2f);
		}
		g.setColour(juce::Colour(palette.warmWhite));
		if (frame.folds())
			dots(box.getX() + DOT_FROM, over, stage);
		// What the ear hears elsewhere: a note between two harmonics, and wherever the breath climbs.
		const int sounds = flute.natural ? flute.keyOf(flute.harmonicOf(n.note)) : n.note;
		const auto ghost = [&](double start, double end, int key)
		{
			const auto up = frame.row(key).withLeft(frame.x(start)).withRight(frame.x(end)).reduced(0.0f, 1.0f);
			g.setColour(sheet.ink().withMultipliedAlpha(LEAP));
			g.fillRoundedRectangle(up, 3.0f);
			g.drawVerticalLine(juce::roundToInt(up.getX()), std::min(up.getCentreY(), box.getCentreY()), std::max(up.getCentreY(), box.getCentreY()));
		};
		if (sounds != n.note)
			ghost(n.start, n.end(), sounds);
		for (const auto &span : BreathBrush::climbed(p, n, flute.stopped))
		{
			if (!frame.folds())
			{
				ghost(span.start, span.end(), sounds + juce::roundToInt(flute.climb(n.note)));
				continue;
			}
			g.setColour(juce::Colour(palette.goldLight));
			g.fillRect(frame.x(span.start), box.getY() - 0.5f, frame.x(span.end()) - frame.x(span.start), 1.5f);
			dots(std::max(frame.x(span.start) + DOT_FROM, box.getX() + DOT_FROM + DOT_GAP * static_cast<float>(stage)), over, 1);
		}
	}
}
