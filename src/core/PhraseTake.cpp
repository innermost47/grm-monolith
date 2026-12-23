// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/PhraseTake.h"
#include <algorithm>
#include <cmath>
#include <utility>
#include "core/GestureTargets.h"
#include "core/PhraseEdit.h"
#include "core/Quantizer.h"

namespace instrument
{
	namespace
	{
		double endOf(const Phrase &phrase) { return phrase.looping() ? phrase.loopEnd : phrase.length; }
	}

	void PhraseTake::add(const PhraseTouch &touch, Phrase &phrase)
	{
		if (phrase.locked[static_cast<std::size_t>(touch.target)])
			return;
		touch.target == LfoNone ? key(touch, phrase) : knob(touch, phrase);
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

	void PhraseTake::key(const PhraseTouch &touch, Phrase &phrase)
	{
		auto &held = keys[static_cast<std::size_t>(std::clamp(touch.note, 0, 127))];
		if (held)
			release(touch.note, touch.position, touch.song, phrase);
		if (touch.value > 0.0f)
			held = Key{touch.position, touch.song, touch.value};
	}

	void PhraseTake::release(int note, double position, double song, Phrase &phrase)
	{
		auto &held = keys[static_cast<std::size_t>(note)];
		const Waiting stroke{note, held->position, std::max(PHRASE_MIN_NOTE, song - held->song), held->velocity, position};
		held.reset();
		if (phrase.quantize.on() && !phrase.drone)
			waiting.push_back(stroke);
		else
			write(stroke, phrase);
	}

	bool PhraseTake::follow(double position, Phrase &phrase)
	{
		const double turn = phrase.looping() ? phrase.loopEnd - phrase.loopStart : phrase.length;
		const double reach = std::min(Quantizer::reach(phrase.quantize), 0.5 * turn);
		const auto left = std::stable_partition(waiting.begin(), waiting.end(), [&](const Waiting &stroke)
		{
			const double gone = position - stroke.released;
			return position < 0.0 || (gone < 0.0 ? gone + turn : gone) > reach;
		});
		const std::vector<Waiting> passed(waiting.begin(), left);
		waiting.erase(waiting.begin(), left);
		for (const auto &stroke : passed)
			write(stroke, phrase);
		return !passed.empty();
	}

	void PhraseTake::write(const Waiting &stroke, Phrase &phrase)
	{
		const double end = std::min(stroke.position + stroke.length, endOf(phrase));
		Quantizer::asPlayed(phrase); // a take is written as it is played, then brought to the grid
		const auto add = [&](double from, double to, bool tied)
		{
			if (to - from < PHRASE_MIN_NOTE * 0.5)
				return;
			const auto fresh = [&](const PhraseNote &n) { return std::any_of(played.begin(), played.end(), [&n](const auto &p) { return Quantizer::isSame(p, n); }); };
			auto &notes = phrase.notes;
			notes.erase(std::remove_if(notes.begin(), notes.end(), [&](const auto &n) { return n.start >= from && n.start < to && !fresh(n); }), notes.end());
			for (auto &n : notes)
				if (n.start < from && n.end() > from && !fresh(n))
					n.length = from - n.start;
			PhraseNote n{from, to - from, stroke.note, stroke.velocity};
			n.tied = tied;
			notes.push_back(n);
			played.push_back(n);
		};
		add(stroke.position, end, false);
		// Held across the loop: it goes on from the loop's start.
		if (stroke.position + stroke.length > end + PHRASE_MIN_NOTE && phrase.looping())
			add(phrase.loopStart, stroke.length >= phrase.loopEnd - phrase.loopStart ? phrase.loopEnd : std::max(stroke.released, phrase.loopStart), true);
		Quantizer::fit(phrase);
		phrase.arrange();
	}

	void PhraseTake::finish(Phrase &phrase)
	{
		for (int t = LfoNone + 1; t < LfoRateBase; ++t)
			close(t, phrase);
		for (int n = 0; n < 128; ++n)
			if (const auto &held = keys[static_cast<std::size_t>(n)])
			{
				// The key is still down where the take ends.
				const double song = std::max(lastSong, held->song + SEQ_STEP_IN_QUARTERS);
				release(n, std::max(lastPosition, held->position), song, phrase);
			}
		for (const auto &stroke : std::exchange(waiting, {}))
			write(stroke, phrase);
		played.clear();
		phrase.arrange();
	}
}
