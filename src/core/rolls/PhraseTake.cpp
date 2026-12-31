// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/rolls/PhraseTake.h"
#include <algorithm>
#include <cmath>
#include <utility>
#include "core/gestures/GestureTargets.h"
#include "core/rolls/PhraseEdit.h"
#include "core/rolls/PhraseLine.h"
#include "core/tuning/MusicalScales.h"
#include "core/sequencer/Quantizer.h"

namespace instrument
{
	namespace
	{
		constexpr double SAME = 1e-6;		   // quarter notes: one moment
		constexpr double SAME_STROKE = 0.0625; // and one stroke, where there is no grid
		double endOf(const Phrase &phrase) { return phrase.looping() ? phrase.loopEnd : phrase.length; }
		double turnOf(const Phrase &phrase) { return phrase.looping() ? phrase.loopEnd - phrase.loopStart : phrase.length; }
		bool onGrid(const Phrase &phrase) { return phrase.quantize.on() && !phrase.drone; }

		// Where the grid brings a stroke: past the end of the loop, to its start.
		double placeOf(const Phrase &phrase, double position)
		{
			const double place = onGrid(phrase) ? Quantizer::nearest(phrase.quantize, position) : position;
			return phrase.looping() && position < phrase.loopEnd && place >= phrase.loopEnd - SAME ? phrase.loopStart : place;
		}
	}

	void PhraseTake::add(const PhraseTouch &touch, Phrase &phrase, const SungWord &word)
	{
		if (phrase.locked[static_cast<std::size_t>(touch.target)])
			return;
		touch.target == LfoNone ? key(touch, phrase, word) : knob(touch, phrase);
		lastPosition = touch.position;
		lastSong = touch.song;
	}

	void PhraseTake::knob(const PhraseTouch &touch, Phrase &phrase)
	{
		auto &stroke = strokes[static_cast<std::size_t>(touch.target)];
		const float value = GestureTargets::travel(touch.target, touch.value);
		const bool held = GestureTargets::isSwitch(touch.target);
		if (!stroke.points.empty())
		{
			const auto last = stroke.points.back();
			const bool turned = touch.position <= last.time;
			if (touch.song - stroke.song > PHRASE_TOUCH_QUARTERS || turned)
				close(touch.target, phrase);
			else if (!held && touch.position - last.time > PHRASE_STEP_QUARTERS && std::abs(value - last.value) > PHRASE_CONTROLLER_STEP)
				// The knob rested, then jumped: it does not slope over the rest.
				stroke.points.push_back({touch.position - PHRASE_STEP_QUARTERS, last.value});
		}
		stroke.points.push_back({touch.position, value});
		stroke.song = touch.song;
		PhraseEdit::write(phrase, touch.target, stroke.points.front().time, stroke.points.back().time, stroke.points);
	}

	void PhraseTake::close(int target, Phrase &phrase)
	{
		auto points = std::move(strokes[static_cast<std::size_t>(target)].points);
		strokes[static_cast<std::size_t>(target)].points.clear();
		if (points.empty())
			return;
		// The last value was heard until the hand let go.
		const double until = std::min(points.back().time + PHRASE_TOUCH_QUARTERS, endOf(phrase));
		if (until > points.back().time)
			points.push_back({until, points.back().value});
		if (!GestureTargets::isSwitch(target))
			points = PhraseEdit::simplify(points, PHRASE_RECORD_TOLERANCE);
		PhraseEdit::write(phrase, target, points.front().time, points.back().time, points);
	}

	void PhraseTake::key(const PhraseTouch &touch, Phrase &phrase, const SungWord &word)
	{
		auto &held = keys[static_cast<std::size_t>(std::clamp(touch.note, 0, 127))];
		if (held)
			release(touch.note, touch.position, touch.song, phrase);
		if (touch.value <= 0.0f)
			return;
		begin(touch, phrase);
		held = Key{touch.position, touch.song, touch.value, touch.paint, word};
	}

	void PhraseTake::begin(const PhraseTouch &touch, Phrase &phrase)
	{
		if (phrase.drone)
			return;
		if (!phrase.paint && rules.grid.on() && !phrase.quantize.on())
		{
			Quantizer::hold(phrase, Phrase::Notes(phrase.notes), false); // what was there does not move
			phrase.quantize = rules.grid;
		}
		const double place = touch.paint.step > 0.0 ? Quantizer::nearest(Quantize{touch.paint.step}, touch.position) : placeOf(phrase, touch.position);
		if (touch.startsRewrite && place <= touch.position && touch.position - place < 0.5 * turnOf(phrase))
			erase(phrase, place, touch.position);
	}

	void PhraseTake::erase(Phrase &phrase, double from, double to)
	{
		if (!phrase.enabled || phrase.drone || phrase.locked[NOTE_LANE])
			return;
		auto &notes = phrase.notes;
		notes.erase(std::remove_if(notes.begin(), notes.end(), [=](const auto &n) { return n.start >= from - SAME && n.start <= to + SAME; }), notes.end());
	}

	void PhraseTake::release(int note, double position, double song, Phrase &phrase)
	{
		auto &held = keys[static_cast<std::size_t>(note)];
		const Waiting stroke{note, held->position, std::max(PHRASE_MIN_NOTE, song - held->song), held->velocity, position, held->song, held->paint, held->word};
		held.reset();
		if (stroke.paint.step > 0.0 || onGrid(phrase))
			waiting.push_back(stroke);
		else
			write(stroke, phrase);
	}

	bool PhraseTake::follow(double position, Phrase &phrase)
	{
		const double turn = turnOf(phrase);
		const double reach = Quantizer::reach(phrase.quantize);
		const auto left = std::stable_partition(waiting.begin(), waiting.end(), [&](const Waiting &stroke)
		{
			const double gone = position - stroke.released;
			double delay = reach;
			if (stroke.paint.step > 0.0)
				delay = paintEnd(stroke) - (stroke.position + stroke.length);
			return position < 0.0 || (gone < 0.0 ? gone + turn : gone) > std::min(0.5 * turn, delay);
		});
		const std::vector<Waiting> passed(waiting.begin(), left);
		waiting.erase(waiting.begin(), left);
		for (const auto &stroke : passed)
			write(stroke, phrase);
		return !passed.empty();
	}

	double PhraseTake::paintEnd(const Waiting &stroke)
	{
		const Quantize grid{stroke.paint.step};
		return std::max(Quantizer::nearest(grid, stroke.position) + grid.grid, Quantizer::nearest(grid, stroke.position + stroke.length));
	}

	void PhraseTake::paint(const Waiting &stroke, Phrase &phrase)
	{
		const auto &brush = stroke.paint;
		const double step = brush.step, edge = endOf(phrase);
		const double first = Quantizer::nearest(Quantize{step}, stroke.position);
		const double span = paintEnd(stroke) - first;
		const double start = first < edge - SAME ? first : phrase.looping() ? phrase.loopStart : std::max(0.0, first - step);
		Phrase ink;
		const auto add = [&](double from, double until, bool tied)
		{
			for (double at = from; at < until - SAME; at += step)
			{
				auto n = PhraseLine::dab(at, until - at, step, stroke.note, stroke.velocity, brush.detached);
				n.tied = tied && !brush.detached;
				n.placed = true;
				ink.notes.push_back(std::move(n));
				if (!brush.detached)
					break;
			}
		};
		const double end = start + (phrase.looping() ? std::min(span, turnOf(phrase)) : span);
		add(start, std::min(end, edge), false);
		if (phrase.looping() && end > edge + SAME)
			add(phrase.loopStart, phrase.loopStart + end - edge, true);
		PhraseLine::tune(ink, MusicalScales::all()[static_cast<std::size_t>(brush.scale)], brush.root);
		auto &notes = phrase.notes;
		for (auto &n : ink.notes)
		{
			// Overdub replaces a repeated touch, without flattening a chord.
			notes.erase(std::remove_if(notes.begin(), notes.end(), [&](const auto &other)
			{
				return other.note == n.note && std::abs(other.start - n.start) < SAME;
			}), notes.end());
			if (!brush.detached && !played.empty())
			{
				auto &last = played.back();
				auto previous = std::find(notes.begin(), notes.end(), last.note);
				if (previous != notes.end() && stroke.song - last.song < turnOf(phrase) && PhraseLine::join(*previous, n))
				{
					last = {*previous, stroke.song};
					continue;
				}
			}
			played.push_back({n, stroke.song});
			notes.push_back(std::move(n));
		}
		phrase.arrange();
	}

	void PhraseTake::write(const Waiting &stroke, Phrase &phrase)
	{
		if (stroke.paint.step > 0.0)
			return paint(stroke, phrase);
		const double end = std::min(stroke.position + stroke.length, endOf(phrase));
		Quantizer::asPlayed(phrase); // a take is written as it is played, then brought to the grid
		const auto add = [&](double from, double to, bool tied)
		{
			if (to - from < PHRASE_MIN_NOTE * 0.5)
				return;
			// Side by side, a note takes the place of the same one; on one line, of whatever was there, but what these hands played
			// in this turn of the loop.
			const auto fresh = [&](const PhraseNote &n)
			{
				return std::any_of(played.begin(), played.end(), [&](const auto &p) { return stroke.song - p.song < turnOf(phrase) - SAME && Quantizer::isSame(p.note, n); });
			};
			const auto within = [&](const PhraseNote &n) { return n.start >= from && n.start < to; };
			const auto again = [&](const PhraseNote &n)
			{
				if (n.note != stroke.note || n.tied != tied)
					return false;
				if (onGrid(phrase) && std::abs(placeOf(phrase, n.start) - placeOf(phrase, from)) < SAME)
					return true;
				return rules.strokes ? !onGrid(phrase) && std::abs(n.start - from) < SAME_STROKE : within(n);
			};
			const bool together = phrase.together() || (rules.strokes && !phrase.drone);
			auto &notes = phrase.notes;
			notes.erase(std::remove_if(notes.begin(), notes.end(), [&](const auto &n) { return together ? again(n) : within(n) && !fresh(n); }), notes.end());
			for (auto &n : notes)
				if (n.start < from && n.end() > from && (together ? n.note == stroke.note && !rules.strokes : !fresh(n)))
					n.length = from - n.start;
			PhraseNote n{from, to - from, stroke.note, stroke.velocity};
			n.tied = tied;
			n.word = stroke.word;
			if (tied && !n.word.none()) // across the loop, its vowel goes on
			{
				n.word = {};
				n.word.holds = n.word.sounds.tied = true;
			}
			notes.push_back(n);
			played.push_back({n, stroke.song});
		};
		add(stroke.position, end, false);
		// Held across the loop: it goes on from the loop's start.
		if (stroke.position + stroke.length > end + PHRASE_MIN_NOTE && phrase.looping())
			add(phrase.loopStart, stroke.length >= phrase.loopEnd - phrase.loopStart ? phrase.loopEnd : std::max(stroke.released, phrase.loopStart), true);
		Quantizer::fit(phrase);
		phrase.arrange();
	}

	void PhraseTake::finish(Phrase &phrase, double beat)
	{
		for (int t = LfoNone + 1; t < PHRASE_LANES; ++t)
			close(t, phrase);
		for (int n = 0; n < 128; ++n)
			if (const auto &held = keys[static_cast<std::size_t>(n)])
			{
				// The key is still down where the take ends.
				const double song = held->paint.step > 0.0 ? std::max(held->song, beat) : std::max(lastSong, held->song + SEQ_STEP_IN_QUARTERS);
				release(n, std::max(lastPosition, held->position), song, phrase);
			}
		for (const auto &stroke : std::exchange(waiting, {}))
			write(stroke, phrase);
		played.clear();
		phrase.arrange();
	}
}
