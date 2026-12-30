// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/rolls/PhraseEvents.h"
#include <algorithm>
#include "core/gestures/GestureTargets.h"
#include "core/rolls/PhraseEdit.h"

namespace instrument
{
	namespace
	{
		constexpr float UP = 0.5f;						  // travel from which it is heard as an event
		constexpr double RISE = 0.2, FALL = 0.35;		  // shares of a call
		constexpr double TOOT = 0.5, CALL = 1.0, SHUT = 0.2, NOSE = 0.4; // quarter notes, those of GestureShapes

		double lasts(int target) { return target == LfoCall ? CALL : target == LfoShut ? SHUT : target == LfoNose ? NOSE : TOOT; }
	}

	bool PhraseEvents::shows(int target) { return target == LfoPitch || std::find(std::begin(KINDS), std::end(KINDS), target) != std::end(KINDS); }

	std::vector<PhraseEvent> PhraseEvents::of(const Phrase &phrase)
	{
		std::vector<PhraseEvent> events;
		for (const int target : KINDS)
		{
			const auto &curve = phrase.curve(target);
			const bool held = GestureTargets::isSwitch(target);
			bool up = !curve.empty() && curve.front().value >= UP;
			double since = 0.0;
			for (std::size_t i = 0; i + 1 < curve.size(); ++i)
			{
				const auto &a = curve[i], &b = curve[i + 1];
				if ((b.value >= UP) == up)
					continue;
				const double at = held || a.value == b.value ? b.time : a.time + (b.time - a.time) * static_cast<double>((UP - a.value) / (b.value - a.value));
				if (up && at > since)
					events.push_back({target, since, at});
				up = !up;
				since = at;
			}
			if (up && phrase.length > since)
				events.push_back({target, since, phrase.length});
		}
		return events;
	}

	void PhraseEvents::write(Phrase &phrase, int target, double at, float rest)
	{
		const bool held = GestureTargets::isSwitch(target);
		const double from = std::clamp(at, 0.0, std::max(0.0, phrase.length - PHRASE_MIN_NOTE)), to = std::min(phrase.length, from + lasts(target)), length = to - from;
		auto &curve = phrase.curve(target);
		if (curve.empty())
			curve = {{0.0, rest}, {phrase.length, rest}};
		const float after = held ? 0.0f : Phrase::valueAt(curve, to, false), before = Phrase::valueAt(curve, from, held);
		const auto points = held ? Phrase::Curve{{from, 1.0f}, {to, after}}
								 : Phrase::Curve{{from, before}, {from + RISE * length, 1.0f}, {to - FALL * length, 1.0f}, {to, after}};
		PhraseEdit::write(phrase, target, from, to, points);
	}

	PhraseEvent PhraseEvents::extent(const Phrase &phrase, PhraseEvent event)
	{
		const auto &curve = phrase.curve(event.target);
		// The whole rise and the whole fall go with it.
		double from = event.from, to = event.to;
		for (const auto &p : curve)
		{
			if (p.time <= event.from && p.value < UP)
				from = p.time;
			if (p.time >= event.to && p.value < UP)
			{
				to = p.time;
				break;
			}
		}
		if (GestureTargets::isSwitch(event.target))
			from = event.from;
		return {event.target, from, to};
	}

	void PhraseEvents::remove(Phrase &phrase, const PhraseEvent &event, float rest)
	{
		const auto span = extent(phrase, event);
		const float low = rest < UP ? rest : 0.0f;
		PhraseEdit::write(phrase, event.target, span.from, span.to, {{span.from, low}, {span.to, low}});
	}

	void PhraseEvents::move(Phrase &phrase, const PhraseEvent &span, double start, float rest)
	{
		const int target = span.target;
		if (phrase.locked[static_cast<std::size_t>(target)] || span.to <= span.from)
			return;
		// Stop before the next gesture of the same kind, including its slopes.
		double left = 0.0, right = phrase.length;
		for (const auto &other : of(phrase))
			if (other.target == target)
			{
				if (other.to <= span.from)
					left = std::min(span.from, extent(phrase, other).to + PHRASE_MIN_NOTE);
				if (other.from >= span.to)
				{
					right = std::max(span.to, extent(phrase, other).from - PHRASE_MIN_NOTE);
					break;
				}
			}
		const double by = std::clamp(start - span.from, left - span.from, right - span.to);
		if (by == 0.0)
			return;
		const auto &curve = phrase.curve(target);
		Phrase::Curve points{{span.from, Phrase::valueAt(curve, span.from, GestureTargets::isSwitch(target))}};
		for (const auto &point : curve)
			if (point.time == span.from)
				points.front() = point;
			else if (point.time > span.from && point.time <= span.to)
				points.push_back(point);
		if (points.back().time < span.to)
			points.push_back({span.to, points.back().value});
		for (auto &point : points)
			point.time += by;
		remove(phrase, span, rest);
		PhraseEdit::write(phrase, target, points.front().time, points.back().time, points);
	}
}
