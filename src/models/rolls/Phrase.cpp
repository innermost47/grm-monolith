// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "models/rolls/Phrase.hpp"
#include "core/rolls/BreathMarks.h"
#include "core/rolls/PhraseEdit.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace instrument
{
	namespace
	{
		double finite(double value, double fallback) { return std::isfinite(value) ? value : fallback; }
	}

	double PhraseNote::offset(double time) const
	{
		return contour.empty() ? 0.0 : Phrase::valueAt(contour, (time - start) / span(), brush == Brush::Legato);
	}

	void PhraseNote::crop(double from, double to)
	{
		if (!contour.empty() && to > from && (from != start || to != end() || uncutLength > 0.0))
		{
			Phrase::Curve part{{0.0, static_cast<float>(offset(from))}};
			for (const auto &point : contour)
			{
				const double time = start + point.time * span();
				if (time > from && time < to)
					part.push_back({(time - from) / (to - from), point.value});
			}
			part.push_back({1.0, static_cast<float>(offset(to))});
			contour = std::move(part);
			forgetDegrees();
		}
		start = from;
		length = to - from;
		uncutLength = 0.0;
	}

	void Phrase::arrange()
	{
		ensemble.reset();
		length = std::clamp(finite(length, PHRASE_MIN_QUARTERS), PHRASE_MIN_QUARTERS, PHRASE_MAX_QUARTERS);
		loopStart = std::clamp(finite(loopStart, 0.0), 0.0, length);
		loopEnd = std::clamp(finite(loopEnd, length), loopStart, length);

		notes.erase(std::remove_if(notes.begin(), notes.end(), [&](const PhraseNote &n)
								   { return !(n.start >= 0.0 && n.start < length && n.length > 0.0); }), notes.end());
		std::stable_sort(notes.begin(), notes.end(), [](const auto &a, const auto &b) { return a.start < b.start; });
		reach.clear();
		anchors.clear();
		flexible = false;
		std::array<double, MIDI_KEY_COUNT> occupied{};
		std::array<std::size_t, MIDI_KEY_COUNT> owners{};
		double latest = 0.0;
		for (auto &n : notes)
		{
			n.length = std::min(n.length, length - n.start);
			n.note = std::clamp(n.note, SEQ_NOTE_MIN, SEQ_NOTE_MAX);
			if (drawnRoll())
			{
				flexible |= paint && n.flexible();
				int key = n.note;
				// Old scores may have several strokes on top of each other.
				// Keep them editable, but give a shared path just one voice.
				int shared = -1;
				if (occupied[static_cast<std::size_t>(key)] > n.start)
					for (int k = SEQ_NOTE_MIN; k <= SEQ_NOTE_MAX; ++k)
						if (occupied[k] > n.start && PhraseEdit::unison(notes[owners[k]], n))
						{
							shared = k;
							break;
						}
				for (int d = 1; shared < 0 && occupied[static_cast<std::size_t>(key)] > n.start && d < MIDI_KEY_COUNT; ++d)
				{
					if (n.note + d <= SEQ_NOTE_MAX && occupied[static_cast<std::size_t>(n.note + d)] <= n.start)
						key = n.note + d;
					else if (n.note - d >= SEQ_NOTE_MIN && occupied[static_cast<std::size_t>(n.note - d)] <= n.start)
						key = n.note - d;
				}
				if (shared >= 0)
					key = shared;
				if (n.end() >= occupied[key])
				{
					owners[key] = anchors.size();
					occupied[key] = n.end();
				}
				anchors.push_back(key);
			}
			latest = std::max(latest, n.end());
			reach.push_back(latest);
		}
		BreathMarks::arrange(breaths);
		for (auto &c : curves)
		{
			c.erase(std::remove_if(c.begin(), c.end(), [&](const GesturePoint &p)
								   { return !(p.time >= 0.0 && p.time <= length && std::isfinite(p.value)); }), c.end());
			std::stable_sort(c.begin(), c.end(), [](const auto &a, const auto &b) { return a.time < b.time; });
			for (auto &p : c)
			{
				p.value = std::clamp(p.value, 0.0f, 1.0f);
				p.bend = std::clamp(p.bend, -1.0f, 1.0f);
			}
		}
	}

	bool Phrase::isUntouched() const { return *this == Phrase{}; }
	bool Phrase::hasCurves() const
	{
		return std::any_of(curves.begin(), curves.end(), [](const Curve &c) { return !c.empty(); });
	}

	bool Phrase::overlaps() const
	{
		for (std::size_t i = 1; i < notes.size(); ++i)
			if (notes[i].start < reach[i - 1] - 0.5 * PHRASE_MIN_NOTE)
				return true;
		return false;
	}

	double Phrase::fold(double elapsed) const
	{
		if (looping())
		{
			if (elapsed >= loopEnd)
				return loopStart + std::fmod(elapsed - loopStart, loopEnd - loopStart);
			return elapsed;
		}
		return elapsed < length ? elapsed : -1.0;
	}

	const PhraseNote *Phrase::noteAt(double position) const
	{
		const PhraseNote *found = nullptr;
		eachSounding(position, [&found](const PhraseNote &note)
		{
			found = &note;
			return false;
		});
		return found;
	}

	double Phrase::nextChange(double position) const
	{
		double next = std::numeric_limits<double>::infinity();
		if (position < 0.0)
			return notes.empty() ? next : notes.front().start;
		const auto it = std::upper_bound(notes.begin(), notes.end(), position, [](double t, const PhraseNote &n) { return t < n.start; });
		if (it != notes.end())
			next = it->start;
		eachSounding(position, [&next](const PhraseNote &note)
		{
			next = std::min(next, note.end());
			return true;
		});
		next = std::min(next, BreathMarks::nextChange(breaths, position));
		return std::min(next, looping() && position < loopEnd ? loopEnd : length);
	}

	double Phrase::sentenceEnd(double position, double shortest) const
	{
		double end = position;
		eachSounding(position, [&end](const PhraseNote &note)
		{
			end = std::max(end, note.end());
			return true;
		});
		for (auto it = std::upper_bound(notes.begin(), notes.end(), position, [](double t, const PhraseNote &n) { return t < n.start; });
			 it != notes.end() && it->start < end + shortest; ++it)
			end = std::max(end, it->end());
		const auto comma = std::lower_bound(breaths.begin(), breaths.end(), position, [](const BreathMark &one, double t) { return one.start < t; });
		return comma != breaths.end() ? std::min(end, comma->start) : end;
	}

	double Phrase::untilNote(double position) const
	{
		const auto from = [&](double at)
		{
			if (const auto *comma = BreathMarks::at(breaths, at))
				at = comma->end();
			if (noteAt(at) != nullptr)
				return at;
			const auto next = std::lower_bound(notes.begin(), notes.end(), at, [](const PhraseNote &n, double t) { return n.start < t; });
			if (next == notes.end())
				return -1.0;
			const auto *over = BreathMarks::at(breaths, next->start);
			return over != nullptr ? over->end() : next->start;
		};
		const double next = from(position);
		if (!looping() || position >= loopEnd)
			return next >= 0.0 && next < length ? next - position : -1.0;
		if (next >= 0.0 && next < loopEnd)
			return next - position;
		const double turned = from(loopStart);
		return turned >= 0.0 && turned < loopEnd ? loopEnd - position + turned - loopStart : -1.0;
	}

	bool Phrase::breathesIn(double position) const { return BreathMarks::at(breaths, position) != nullptr; }

	float Phrase::valueAt(const Curve &curve, double position, bool held)
	{
		if (curve.empty())
			return 0.0f;
		const auto next = std::upper_bound(curve.begin(), curve.end(), position, [](double t, const GesturePoint &p) { return t < p.time; });
		if (next == curve.begin())
			return curve.front().value;
		const auto &from = *(next - 1);
		if (held || next == curve.end())
			return from.value;
		const double share = (position - from.time) / (next->time - from.time);
		const double way = from.bend == 0.0f ? share
			: from.bend < 0.0f ? std::pow(share, std::exp2(-PHRASE_BEND_OCTAVES * from.bend))
							   : 1.0 - std::pow(1.0 - share, std::exp2(PHRASE_BEND_OCTAVES * from.bend));
		return from.value + static_cast<float>(way) * (next->value - from.value);
	}

	bool Phrase::operator==(const Phrase &o) const
	{
		return enabled == o.enabled && length == o.length && loop == o.loop && loopStart == o.loopStart && loopEnd == o.loopEnd &&
			   notes == o.notes && curves == o.curves && breaths == o.breaths && hiddenBreaths == o.hiddenBreaths && automates == o.automates && locked == o.locked && drone == o.drone && paint == o.paint && flute == o.flute && voice == o.voice && waiting == o.waiting && dice == o.dice && spelling == o.spelling && detached == o.detached && legacyLine == o.legacyLine && paintStep == o.paintStep && asides == o.asides &&
			   chords == o.chords && quantize == o.quantize && lent == o.lent && hiddenNotes == o.hiddenNotes && hiddenCurves == o.hiddenCurves &&
			   savedLoopStart == o.savedLoopStart && savedLoopEnd == o.savedLoopEnd;
	}
}
