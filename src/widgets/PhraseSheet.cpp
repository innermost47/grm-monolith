// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PhraseSheet.h"
#include <cmath>
#include "../core/PhraseEdit.h"
#include "../core/Quantizer.h"

using instrument::Phrase;
using instrument::PhraseEdit;

namespace { constexpr double MIN_VISIBLE = 0.25, SPARE = 1.05; } // quarter notes, and how far beyond the end one can look

void PhraseSheet::open(int newPattern, int newTrack, const instrument::PhraseView &view, juce::Colour ink)
{
	pattern = newPattern;
	track = newTrack;
	shown = view;
	colour = ink;
	seen = sequencer.phrases.get(pattern, track);
	changed();
}

void PhraseSheet::changed()
{
	if (onChange)
		onChange();
}

const Phrase &PhraseSheet::drawn() const
{
	static const Phrase none;
	return seen != nullptr ? *seen : none;
}

bool PhraseSheet::refresh()
{
	auto now = sequencer.phrases.get(pattern, track);
	if (now == seen)
		return false;
	seen = std::move(now);
	changed();
	return true;
}

void PhraseSheet::setVoice(const instrument::NoteVoice &now)
{
	if (voice == now)
		return;
	voice = now;
	changed();
}

double PhraseSheet::playhead() const
{
	return sequencer.phrasePattern.load() == pattern ? sequencer.phrasePositions[static_cast<std::size_t>(track)].load() : -1.0;
}

void PhraseSheet::followPlayhead()
{
	const double at = playhead();
	if (at >= 0.0 && gestures == 0 && !juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown() && (at < shown.start || at > shown.end))
		setView(at, at + shown.end - shown.start);
}

void PhraseSheet::begin()
{
	if (gestures++ == 0)
		edits.beginSequence();
}

void PhraseSheet::end()
{
	if (--gestures == 0)
		edits.endSequence();
	changed();
}

void PhraseSheet::publish(Phrase phrase, Touched touched)
{
	PhraseEdit::keepLocked(drawn(), phrase);
	phrase.enabled |= touched == Touched::Notes && !phrase.locked[instrument::NOTE_LANE];
	phrase.automates = !phrase.enabled;
	phrase.arrange();
	sequencer.phrases.set(pattern, track, std::move(phrase));
	seen = sequencer.phrases.get(pattern, track);
	changed();
}

void PhraseSheet::edit(Touched touched, const std::function<void(Phrase &)> &change)
{
	begin();
	auto p = phrase();
	change(p);
	publish(std::move(p), touched);
	end();
}

void PhraseSheet::quantize(const instrument::Quantize &grid)
{
	edit(Touched::Curves, [&grid](Phrase &p)
	{
		p.quantize = grid;
		if (p.enabled) // the steps have their own
			instrument::Quantizer::fit(p);
	});
}

void PhraseSheet::setView(double start, double end)
{
	const double longest = std::max(drawn().length * SPARE, MIN_VISIBLE);
	const double span = juce::jlimit(MIN_VISIBLE, longest, end - start);
	shown.start = juce::jlimit(0.0, longest - span, start);
	shown.end = shown.start + span;
	changed();
}

void PhraseSheet::select(double from, double to)
{
	shown.selectionStart = std::max(0.0, std::min(from, to));
	shown.selectionEnd = std::min(std::max(from, to), drawn().length);
	changed();
}

void PhraseSheet::setLane(int lane)
{
	shown.lane = lane;
	changed();
}

PhraseSheet::Stretch PhraseSheet::stretch() const
{
	if (shown.hasSelection())
		return {shown.selectionStart, shown.selectionEnd};
	return {0.0, drawn().length};
}

PhraseSheet::Stretch PhraseSheet::piece() const
{
	if (seesSelection())
		return stretch();
	const double bar = grid().barQuarters(), length = drawn().length;
	return {std::min(length, std::floor(shown.start / bar + 1e-6) * bar), std::min(length, std::ceil(shown.end / bar - 1e-6) * bar)};
}

double PhraseSheet::snapped(double time, const juce::ModifierKeys &mods) const
{
	if (snap > 0.0 && !mods.isCommandDown())
		time = std::round(time / snap) * snap;
	return std::max(0.0, time);
}

void PhraseSheet::lock(int lane, bool on)
{
	edit(Touched::Curves, [&](Phrase &p) { p.locked[static_cast<std::size_t>(lane)] = on; });
}

void PhraseSheet::copy(instrument::PhraseLanes lanes, Stretch part) { clipboard = PhraseEdit::copy(phrase(), lanes, part.first, part.second); }

// A curve copied alone goes to the curve it is pasted on.
void PhraseSheet::paste(int lane, double at)
{
	if (clipboard.length <= 0.0)
		return;
	const auto clip = PhraseEdit::onLane(clipboard, lane);
	edit(touchedBy(clip.lanes), [&](Phrase &p) { PhraseEdit::paste(p, clip, at); });
}

void PhraseSheet::confirmErase(instrument::PhraseLanes lanes)
{
	lanes &= ~drawn().locked;
	if (lanes.none())
		return;
	const bool notes = lanes[instrument::NOTE_LANE], whole = !shown.hasSelection();
	confirm(!whole, notes ? "Delete notes" : "Delete a movement", juce::String("Delete ") + (notes ? "the notes" : "what is drawn") + (whole ? " of the whole phrase?" : " in the selection?"),
		[this, lanes] { erase(lanes, stretch()); });
}

void PhraseSheet::erase(instrument::PhraseLanes lanes, Stretch part)
{
	edit(touchedBy(lanes), [&](Phrase &p) { PhraseEdit::erase(p, lanes, part.first, part.second); });
}

void PhraseSheet::duplicate(instrument::PhraseLanes lanes, Stretch part)
{
	const auto [from, to] = part;
	const double length = to - from, start = to;
	edit(touchedBy(lanes), [&, from = from](Phrase &p)
	{
		const auto clip = PhraseEdit::copy(p, lanes, from, start);
		if (start + length > p.length)
			PhraseEdit::resize(p, start + length);
		PhraseEdit::paste(p, clip, start);
	});
	select(start, start + length);
	setView(shown.start, std::max(shown.end, shown.selectionEnd));
}
