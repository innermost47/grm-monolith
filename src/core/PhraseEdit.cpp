// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/PhraseEdit.h"
#include <algorithm>
#include <cmath>
#include "core/GestureTargets.h"

namespace instrument
{
	namespace
	{
		bool inside(double t, double from, double to) { return t >= from && t <= to; }

		auto firstAfter(Phrase::Curve &curve, double time)
		{
			return std::upper_bound(curve.begin(), curve.end(), time, [](double t, const GesturePoint &p) { return t < p.time; });
		}
	}

	bool PhraseEdit::unison(const PhraseNote &a, const PhraseNote &b)
	{
		const double start = std::max(a.start, b.start), end = std::min(a.end(), b.end());
		if (start >= end)
			return false;
		if (a.contour.empty() && b.contour.empty())
			return a.note == b.note;
		// Compare the sounding paths, not the spare keys used for independent
		// bends. A crossing at a single point is a legitimate pair of voices.
		const auto same = [&](double t)
		{
			return std::abs((a.note + a.offset(t)) - (b.note + b.offset(t))) < 1.0e-5;
		};
		if (!same(start) || !same((start + end) * 0.5) || !same(std::nextafter(end, start)))
			return false;
		for (const auto *note : {&a, &b})
			for (const auto &p : note->contour)
			{
				const double t = note->start + p.time * note->span();
				if (t > start && t < end && !same(t))
					return false;
			}
		return true;
	}

	void PhraseEdit::protectNotes(const Phrase &before, Phrase &after)
	{
		const auto &source = before.notes;
		const auto &notes = after.notes;
		if (notes.size() < 2)
			return;
		// Match each original once. Never count the previous mouse position
		// as part of the score and never clean up unrelated legacy notes.
		std::vector<bool> used(source.size()), original(notes.size());
		std::size_t preserved = 0, first = 0;
		for (std::size_t i = 0; i < notes.size(); ++i)
		{
			while (first < source.size() && source[first].start < notes[i].start)
				++first;
			for (auto j = first; j < source.size() && source[j].start == notes[i].start; ++j)
				if (!used[j] && source[j] == notes[i])
				{
					used[j] = original[i] = true;
					++preserved;
					break;
				}
		}
		if (preserved == notes.size())
			return;
		Phrase::Notes result;
		bool clipped = false;
		result.reserve(notes.size());
		for (std::size_t i = 0; i < notes.size(); ++i)
		{
			const auto &n = notes[i];
			double cursor = n.start;
			const auto append = [&](double end)
			{
				if (end - cursor < PHRASE_MIN_NOTE)
					return;
				auto &part = result.emplace_back(n);
				part.crop(cursor, end);
				part.settle(after.quantize.on());
				part.ink.clear();
				part.strokeId = 0;
				part.pinA = std::clamp((n.start + n.pinA * n.length - cursor) / part.length, 0.0, 1.0);
				part.pinB = std::clamp((n.start + n.pinB * n.length - cursor) / part.length, 0.0, 1.0);
			};
			if (!original[i])
			{
				auto j = static_cast<std::size_t>(std::upper_bound(after.reach.begin(), after.reach.end(), cursor) - after.reach.begin());
				for (; j < notes.size() && notes[j].start < n.end(); ++j)
				{
					const auto &other = notes[j];
					if ((j >= i && !original[j]) || other.end() <= cursor || !unison(n, other))
						continue;
					if (preserved != source.size())
					{
						// A move or a resize must never lose its source on collision.
						after = before;
						return;
					}
					clipped = true;
					append(other.start);
					cursor = other.end();
				}
			}
			if (cursor == n.start)
				result.push_back(n);
			else
				append(n.end());
		}
		if (clipped)
		{
			after.notes = std::move(result);
			after.arrange();
		}
	}

	int PhraseEdit::insert(Phrase::Curve &curve, GesturePoint point)
	{
		return static_cast<int>(curve.insert(firstAfter(curve, point.time), point) - curve.begin());
	}

	void PhraseEdit::anchor(Phrase::Curve &curve, double time, bool held)
	{
		if (curve.empty())
			return;
		const auto next = firstAfter(curve, time);
		if (next == curve.begin() || next == curve.end() || (next - 1)->time == time || (next - 1)->bend == 0.0f || held)
		{
			insert(curve, {time, Phrase::valueAt(curve, time, held)});
			return;
		}
		// The part of a power curve next to its origin is the same power curve; the other part is drawn in steps.
		const auto before = curve;
		const auto from = *(next - 1), to = *next;
		const bool originFirst = from.bend < 0.0f;
		Phrase::Curve added;
		for (int k = 0; k <= PHRASE_BEND_STEPS; ++k)
		{
			const double share = static_cast<double>(k) / PHRASE_BEND_STEPS;
			const double t = originFirst ? time + share * (to.time - time) : from.time + share * (time - from.time);
			if (t > from.time && t < to.time)
				added.push_back({t, Phrase::valueAt(before, t, false)});
		}
		const auto index = next - curve.begin();
		if (!originFirst)
		{
			curve[static_cast<std::size_t>(index - 1)].bend = 0.0f;
			added.back().bend = from.bend;
		}
		curve.insert(curve.begin() + index, added.begin(), added.end());
	}

	void PhraseEdit::write(Phrase &phrase, int target, double from, double to, const Phrase::Curve &points)
	{
		auto &curve = phrase.curve(target);
		const bool held = GestureTargets::isSwitch(target);
		anchor(curve, from, held);
		anchor(curve, to, held);
		// Of two points at the same moment, the first belongs to what comes before and the last to what follows.
		Phrase::Curve result;
		for (const auto &p : curve)
			if (p.time < from || (p.time == from && (result.empty() || result.back().time < from)))
				result.push_back(p);
		if (!result.empty())
			result.back().bend = 0.0f;
		if (!result.empty() && !points.empty() && result.back().time == points.front().time && result.back().value == points.front().value)
			result.pop_back();
		const auto after = std::find_if(curve.begin(), curve.end(), [&](const auto &p) { return p.time > to; });
		const auto last = after != curve.begin() && (after - 1)->time == to ? after - 1 : after;
		result.insert(result.end(), points.begin(), points.end());
		if (!points.empty() && last != curve.end())
			result.back().bend = 0.0f;
		const bool same = !points.empty() && last != after && points.back().time == last->time && points.back().value == last->value;
		if (same)
			result.back() = *last;
		result.insert(result.end(), same ? last + 1 : last, curve.end());
		curve = std::move(result);
	}

	void PhraseEdit::erase(Phrase &phrase, PhraseLanes lanes, double from, double to)
	{
		if (lanes[NOTE_LANE])
			phrase.notes.erase(std::remove_if(phrase.notes.begin(), phrase.notes.end(), [&](const auto &n) { return n.start >= from && n.start < to; }), phrase.notes.end());
		for (int t = LfoNone + 1; t < LfoRateBase; ++t)
			if (lanes[static_cast<std::size_t>(t)])
			{
				auto &c = phrase.curve(t);
				c.erase(std::remove_if(c.begin(), c.end(), [&](const auto &p) { return inside(p.time, from, to); }), c.end());
			}
	}

	PhraseClip PhraseEdit::copy(const Phrase &phrase, PhraseLanes lanes, double from, double to)
	{
		PhraseClip clip;
		clip.length = to - from;
		clip.lanes = lanes;
		if (lanes[NOTE_LANE])
			for (auto n : phrase.notes)
			{
				const double end = std::min(n.end(), to);
				n.crop(std::max(n.start, from), end);
				n.start -= from;
				if (n.length > 0.0)
					clip.notes.push_back(n);
			}
		for (int t = LfoNone + 1; t < LfoRateBase; ++t)
		{
			if (!lanes[static_cast<std::size_t>(t)] || phrase.curve(t).empty())
				continue;
			auto curve = phrase.curve(t);
			anchor(curve, from, GestureTargets::isSwitch(t));
			anchor(curve, to, GestureTargets::isSwitch(t));
			for (auto p : curve)
				if (inside(p.time, from, to))
				{
					p.time -= from;
					clip.curves[static_cast<std::size_t>(t)].push_back(p);
				}
		}
		return clip;
	}

	void PhraseEdit::paste(Phrase &phrase, const PhraseClip &clip, double at)
	{
		const double end = std::min(at + clip.length, phrase.length);
		if (clip.lanes[NOTE_LANE])
		{
			// What was sounding before the stretch stops there, what was in it is replaced.
			erase(phrase, lane(NOTE_LANE), at, end);
			for (auto &n : phrase.notes)
				if (n.start < at && n.end() > at)
				{
					n.crop(n.start, at);
					n.settle(phrase.quantize.on());
				}
			for (auto n : clip.notes)
			{
				n.start += at;
				n.settle(phrase.quantize.on());
				if (n.start < end)
					phrase.notes.push_back(n);
			}
		}
		for (int t = LfoNone + 1; t < LfoRateBase; ++t)
		{
			auto points = clip.curves[static_cast<std::size_t>(t)];
			if (!clip.lanes[static_cast<std::size_t>(t)] || points.empty())
				continue;
			for (auto &p : points)
				p.time += at;
			points.erase(std::remove_if(points.begin(), points.end(), [&](const auto &p) { return p.time > end; }), points.end());
			write(phrase, t, at, end, points);
		}
		phrase.arrange();
	}

	PhraseClip PhraseEdit::onLane(PhraseClip clip, int target)
	{
		if (clip.lanes.count() != 1 || clip.lanes[NOTE_LANE] || target == NOTE_LANE || clip.lanes[static_cast<std::size_t>(target)])
			return clip;
		for (std::size_t t = 0; t < clip.curves.size(); ++t)
			if (clip.lanes[t])
				clip.curves[static_cast<std::size_t>(target)] = std::move(clip.curves[t]);
		if (GestureTargets::isSwitch(target))
			for (auto &p : clip.curves[static_cast<std::size_t>(target)])
				p.value = std::round(p.value);
		clip.lanes = lane(target);
		return clip;
	}

	void PhraseEdit::resize(Phrase &phrase, double length)
	{
		length = std::clamp(length, PHRASE_MIN_QUARTERS, PHRASE_MAX_QUARTERS);
		if (length == phrase.length)
			return;

		// Rejoin the hidden suffix before splitting at the new edge. Only a
		// note still reaching the previous edge can recover its old duration.
		for (auto &note : phrase.notes)
		{
			if (note.uncutLength > 0.0 && std::abs(note.end() - phrase.length) < 1e-9)
				note.length = note.uncutLength;
			note.uncutLength = 0.0;
		}
		phrase.notes.insert(phrase.notes.end(), phrase.hiddenNotes.begin(), phrase.hiddenNotes.end());
		phrase.hiddenNotes.clear();
		for (auto &note : phrase.notes)
			if (note.start >= length)
				phrase.hiddenNotes.push_back(note);
			else if (note.length > length - note.start)
				note.uncutLength = note.length;

		for (const auto &[target, points] : phrase.hiddenCurves)
		{
			auto &curve = phrase.curve(target);
			curve.insert(curve.end(), points.begin(), points.end());
		}
		phrase.hiddenCurves.clear();
		for (int target = LfoNone + 1; target < LfoRateBase; ++target)
			for (const auto &point : phrase.curve(target))
				if (point.time > length)
					phrase.hiddenCurves[target].push_back(point);

		// Moving a loop handle while shortened supersedes the saved range.
		const bool resume = phrase.savedLoopEnd > phrase.length &&
							phrase.loopStart == std::min(phrase.savedLoopStart, phrase.length) && phrase.loopEnd == phrase.length;
		if (resume)
		{
			phrase.loopStart = phrase.savedLoopStart;
			phrase.loopEnd = phrase.savedLoopEnd;
		}
		else if (phrase.loopStart == 0.0 && phrase.loopEnd == phrase.length)
			phrase.loopEnd = length;
		phrase.savedLoopStart = phrase.loopEnd > length ? phrase.loopStart : 0.0;
		phrase.savedLoopEnd = phrase.loopEnd > length ? phrase.loopEnd : 0.0;
		phrase.length = length;
		phrase.arrange();
	}

	void PhraseEdit::keepLocked(const Phrase &before, Phrase &after)
	{
		const auto kept = before.locked & after.locked;
		if (kept.none())
			return;
		// A duplicate can lengthen the phrase and write in the same gesture.
		// Restore locked lanes as they would be after the resize alone.
		const auto restore = [&](const Phrase &source)
		{
			if (kept[NOTE_LANE])
				after.notes = source.notes;
			for (int target = NOTE_LANE + 1; target < LfoRateBase; ++target)
				if (kept[static_cast<std::size_t>(target)])
					after.curve(target) = source.curve(target);
		};
		if (before.length == after.length)
			return restore(before);
		auto resized = before;
		resize(resized, after.length);
		restore(resized);
	}

	Phrase::Notes PhraseEdit::notesOf(const TrackPattern::Steps &steps, const SequencerGrid &grid, double length)
	{
		Phrase::Notes notes;
		const double step = grid.quarters(), whole = grid.sceneQuarters();
		const int count = grid.count();
		for (double start = 0.0; start < length; start += whole)
			for (int i = 0; i < count; ++i)
			{
				const auto &s = steps[static_cast<std::size_t>(i)];
				if (!s.gate.load())
					continue;
				PhraseNote n;
				n.start = start + i * step;
				n.note = s.note.load();
				n.velocity = s.velocity.load();
				int until = i + 1;
				if (s.hold.load())
					while (until < count && !steps[static_cast<std::size_t>(until)].gate.load())
						++until;
				// A slide reaches into the next step, which glides from it.
				n.length = (until - i + (s.slide.load() ? 0.5 : 0.0)) * step;
				notes.push_back(n);
			}
		return notes;
	}

	void PhraseEdit::takeSteps(Phrase &phrase, Phrase::Notes steps)
	{
		phrase.notes = std::move(steps);
		phrase.arrange();
		phrase.chords = !phrase.overlaps();
	}

	Phrase PhraseEdit::fromSteps(const TrackPattern::Steps &steps, const SequencerGrid &grid)
	{
		Phrase phrase;
		phrase.enabled = true;
		phrase.length = phrase.loopEnd = std::ceil(static_cast<double>(PHRASE_DEFAULT_BARS) / grid.barCount()) * grid.sceneQuarters();
		takeSteps(phrase, notesOf(steps, grid, phrase.length));
		return phrase;
	}

	Phrase::Notes PhraseEdit::carriedOn(const Phrase &phrase, const std::vector<DrawnStep> &before, const std::vector<DrawnStep> &after, const TrackPattern::Steps &steps, const SequencerGrid &grid)
	{
		const auto stepOf = [&grid](const PhraseNote &note) { return static_cast<std::size_t>(std::max(0LL, std::llround(note.start / grid.quarters()))); };
		const auto stays = [&](std::size_t step) { return step < before.size() && step < after.size() && before[step].gate && after[step].gate && before[step].note == after[step].note; };
		Phrase::Notes notes;
		std::vector<bool> kept(after.size());
		for (auto note : phrase.notes)
			if (const auto step = stepOf(note); stays(step))
			{
				kept[step] = true;
				note.velocity = std::clamp(note.velocity + after[step].velocity - before[step].velocity, 0.0f, 1.0f);
				notes.push_back(note);
			}
		for (const auto &note : notesOf(steps, grid, phrase.length))
			if (const auto step = stepOf(note); step >= kept.size() || !kept[step])
				notes.push_back(note);
		std::stable_sort(notes.begin(), notes.end(), [](const PhraseNote &a, const PhraseNote &b) { return a.start < b.start; });
		if (!phrase.chords) // a line: what was held gives way to what comes in the middle of it
			for (std::size_t n = 0; n + 1 < notes.size(); ++n)
				if (const auto step = stepOf(notes[n]), then = stepOf(notes[n + 1]); then < after.size() && !stays(then) && notes[n].end() > notes[n + 1].start && !after[std::min(step, after.size() - 1)].slide)
				{
					notes[n].length = std::max(0.25 * grid.quarters(), notes[n + 1].start - notes[n].start);
					notes[n].held = 0.0;
				}
		return notes;
	}

	std::vector<PhraseEdit::Step> PhraseEdit::overSteps(const Phrase &phrase, const SequencerGrid &grid)
	{
		const double length = grid.quarters();
		std::vector<Step> line(static_cast<std::size_t>(grid.count()));
		for (std::size_t k = 0; k < phrase.notes.size(); ++k)
		{
			const auto &n = phrase.notes[k];
			const auto i = static_cast<std::size_t>(std::llround(n.start / length));
			if (i >= line.size() || line[i].on)
				continue;
			const auto next = std::find_if(phrase.notes.begin() + static_cast<std::ptrdiff_t>(k), phrase.notes.end(), [&](const auto &o) { return o.start > n.start; });
			const bool slides = !phrase.together() && next != phrase.notes.end() && next->start < n.end();
			// A held step lasts until the next one: nearer to it than to a single step.
			line[i] = {true, (slides ? next->start - n.start : n.length) > 1.5 * length, slides, n.note, n.velocity};
		}
		return line;
	}

	bool PhraseEdit::tells(const TrackPattern::Steps &steps, const Phrase &phrase, const SequencerGrid &grid)
	{
		const auto line = overSteps(phrase, grid);
		for (std::size_t i = 0; i < line.size() && static_cast<double>(i) * grid.quarters() < phrase.length; ++i)
		{
			const auto &s = steps[i];
			if (s.gate.load() != line[i].on)
				return false;
			if (line[i].on && (s.note.load() != line[i].note || s.velocity.load() != line[i].velocity || s.hold.load() != line[i].hold || s.slide.load() != line[i].slide))
				return false;
		}
		return true;
	}

	void PhraseEdit::toSteps(const Phrase &phrase, TrackPattern::Steps &steps, const SequencerGrid &grid)
	{
		const auto line = overSteps(phrase, grid);
		for (std::size_t i = 0; i < line.size(); ++i)
		{
			auto &s = steps[i];
			s.gate.store(line[i].on);
			if (!line[i].on)
				continue;
			s.note.store(line[i].note);
			s.velocity.store(line[i].velocity);
			s.hold.store(line[i].hold);
			s.slide.store(line[i].slide);
		}
	}

	void PhraseEdit::split(Phrase &phrase, double time)
	{
		const auto count = phrase.notes.size();
		for (std::size_t i = 0; i < count; ++i)
		{
			auto &n = phrase.notes[i];
			if (n.start < time && n.end() > time)
			{
				auto tail = n;
				tail.crop(time, n.end());
				n.crop(n.start, time);
				n.settle(phrase.quantize.on());
				tail.settle(phrase.quantize.on());
				phrase.notes.push_back(tail);
			}
		}
		phrase.arrange();
	}

	void PhraseEdit::shift(Phrase &phrase, PhraseLanes lanes, double from, double to, double quarters, int semitones, float travel, float scale)
	{
		if (lanes[NOTE_LANE])
			for (auto &n : phrase.notes)
				if (n.start >= from && n.start < to)
				{
					if (quarters != 0.0)
						n.settle(phrase.quantize.on());
					n.start = std::max(0.0, n.start + quarters);
					if (semitones != 0)
						n.forgetDegrees();
					n.note += semitones;
				}
		for (int t = LfoNone + 1; t < LfoRateBase; ++t)
		{
			if (!lanes[static_cast<std::size_t>(t)])
				continue;
			auto &c = phrase.curve(t);
			// Moved points take the place of those they arrive on.
			c.erase(std::remove_if(c.begin(), c.end(), [&](const auto &p) { return quarters != 0.0 && !inside(p.time, from, to) && inside(p.time, from + quarters, to + quarters); }), c.end());
			float low = 1.0f, high = 0.0f;
			for (const auto &p : c)
				if (inside(p.time, from, to))
				{
					low = std::min(low, p.value);
					high = std::max(high, p.value);
				}
			const float middle = 0.5f * (low + high);
			for (auto &p : c)
				if (inside(p.time, from, to))
				{
					p.time = std::clamp(p.time + quarters, 0.0, phrase.length);
					p.value = middle + (p.value - middle) * scale + travel;
				}
		}
		phrase.arrange();
	}

	void PhraseEdit::raise(Phrase &phrase, int target, double from, double to, float by, float knob)
	{
		if (phrase.curve(target).empty())
			phrase.curve(target) = {{0.0, knob}};
		auto points = copy(phrase, lane(target), from, to).curves[static_cast<std::size_t>(target)];
		// Of two points at an edge, only one belongs to the stretch.
		while (points.size() > 1 && points[1].time <= 0.0)
			points.erase(points.begin());
		while (points.size() > 1 && points[points.size() - 2].time >= to - from)
			points.pop_back();
		for (auto &p : points)
		{
			p.time += from;
			p.value = std::clamp(p.value + by, 0.0f, 1.0f);
		}
		write(phrase, target, from, to, points);
		phrase.arrange();
	}

	Phrase::Curve PhraseEdit::simplify(const Phrase::Curve &points, float tolerance)
	{
		if (points.size() < 3)
			return points;
		std::vector<bool> keep(points.size(), false);
		keep.front() = keep.back() = true;
		std::vector<std::pair<std::size_t, std::size_t>> spans{{0, points.size() - 1}};
		while (!spans.empty())
		{
			const auto [a, b] = spans.back();
			spans.pop_back();
			const double width = points[b].time - points[a].time;
			float farthest = tolerance;
			std::size_t split = 0;
			for (std::size_t i = a + 1; i < b; ++i)
			{
				const double share = width > 0.0 ? (points[i].time - points[a].time) / width : 0.0;
				const float line = points[a].value + static_cast<float>(share) * (points[b].value - points[a].value);
				const float distance = std::abs(points[i].value - line);
				if (distance > farthest)
				{
					farthest = distance;
					split = i;
				}
			}
			if (split != 0)
			{
				keep[split] = true;
				spans.push_back({a, split});
				spans.push_back({split, b});
			}
		}
		Phrase::Curve result;
		for (std::size_t i = 0; i < points.size(); ++i)
			if (keep[i])
				result.push_back(points[i]);
		return result;
	}
}
