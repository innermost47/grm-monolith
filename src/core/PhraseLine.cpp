// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/PhraseLine.h"
#include <algorithm>
#include <cmath>
#include <set>
#include "core/GestureTargets.h"
#include "core/PhraseEdit.h"

namespace instrument
{
	void PhraseLine::hold(Phrase &phrase, int note, float velocity)
	{
		phrase.notes = {{0.0, phrase.length, note, velocity}};
		phrase.arrange();
	}

	double PhraseLine::pitchAt(const Phrase &phrase, const PhraseNote &note, double time, double knob)
	{
		const auto &curve = phrase.curve(LfoPitch);
		return note.note + (curve.empty() ? 0.0 : GestureTargets::value(LfoPitch, Phrase::valueAt(curve, time, false)) - knob);
	}

	void PhraseLine::silence(Phrase &phrase, double from, double to)
	{
		PhraseEdit::split(phrase, from);
		PhraseEdit::split(phrase, to);
		PhraseEdit::erase(phrase, PhraseEdit::lane(NOTE_LANE), from, to - TOUCHING);
		phrase.arrange();
	}

	void PhraseLine::holdUnder(Phrase &phrase, double from, double to, int fresh)
	{
		for (double at = from; at < to - TOUCHING;)
		{
			if (const auto *sounding = phrase.noteAt(at))
			{
				at = sounding->end();
				continue;
			}
			double until = to;
			auto before = phrase.notes.end(), after = phrase.notes.end();
			for (auto n = phrase.notes.begin(); n != phrase.notes.end(); ++n)
			{
				if (n->start <= at && std::abs(n->end() - at) < TOUCHING)
					before = n;
				if (n->start > at && n->start <= until + TOUCHING)
				{
					until = std::min(until, n->start);
					after = n;
					break;
				}
			}
			// What it touches goes on: a held note does not begin again.
			if (before != phrase.notes.end())
			{
				before->length = until - before->start;
				if (after != phrase.notes.end() && after->note == before->note && std::abs(after->start - until) < TOUCHING)
				{
					before->length = after->end() - before->start;
					phrase.notes.erase(after);
				}
			}
			else if (after != phrase.notes.end() && std::abs(after->start - until) < TOUCHING)
			{
				after->length = after->end() - at;
				after->start = at;
			}
			else
				phrase.notes.push_back({at, until - at, fresh, SEQ_DEFAULT_VELOCITY});
			phrase.arrange();
			at = until;
		}
	}

	void PhraseLine::write(Phrase &phrase, const Line &line, double knob)
	{
		if (line.empty() || !(line.back().time > line.front().time))
			return;
		const double from = std::clamp(line.front().time, 0.0, phrase.length), to = std::clamp(line.back().time, 0.0, phrase.length);
		if (!(to > from))
			return;
		holdUnder(phrase, from, to, std::clamp(static_cast<int>(std::lround(line.front().semitones)), SEQ_NOTE_MIN, SEQ_NOTE_MAX));
		auto &curve = phrase.curve(LfoPitch);
		if (curve.empty())
		{
			const float rest = GestureTargets::travel(LfoPitch, static_cast<float>(knob));
			curve = {{0.0, rest}, {phrase.length, rest}};
		}

		Phrase::Curve drawn;
		for (const auto &p : line)
			drawn.push_back({std::clamp(p.time, from, to), static_cast<float>(p.semitones)});
		drawn = PhraseEdit::simplify(drawn, TOLERANCE);
		// Where one note takes over from another, the knob jumps so that the line does not.
		std::set<double> seams;
		for (const auto &n : phrase.notes)
			for (const double t : {n.start, n.end()})
				if (t > from + TOUCHING && t < to - TOUCHING)
					seams.insert(t);
		const auto turned = [&](double time, float pitch, double looked) -> GesturePoint
		{
			const auto *note = phrase.noteAt(looked);
			return {time, note != nullptr ? GestureTargets::travel(LfoPitch, static_cast<float>(knob + pitch - note->note)) : Phrase::valueAt(phrase.curve(LfoPitch), time, false)};
		};
		Phrase::Curve points;
		auto seam = seams.begin();
		for (std::size_t i = 0; i < drawn.size(); ++i)
		{
			for (; seam != seams.end() && *seam <= drawn[i].time; ++seam)
			{
				const float pitch = Phrase::valueAt(drawn, *seam, false);
				points.push_back(turned(*seam, pitch, *seam - TOUCHING));
				points.push_back(turned(*seam, pitch, *seam + TOUCHING));
			}
			if (!points.empty() && points.back().time == drawn[i].time)
				continue;
			points.push_back(turned(drawn[i].time, drawn[i].value, i + 1 < drawn.size() ? drawn[i].time + TOUCHING : drawn[i].time - TOUCHING));
		}
		PhraseEdit::write(phrase, LfoPitch, from, to, points);
	}
}
