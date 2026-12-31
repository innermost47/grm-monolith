// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/rolls/sung/VoiceBrush.h"
#include <algorithm>
#include <cmath>
#include "core/engine/CoreConstants.hpp"
#include "core/rolls/PhraseEdit.h"
#include "core/winds/VocalConstants.hpp"

namespace instrument
{
	namespace
	{
		constexpr float LINE = 0.05f, SHAKEN = 0.004f; // semitones a straight line may miss
		constexpr int A_TURN = 12;					   // points
		constexpr double EDGE = 1.0e-6;				   // of a note
		constexpr double NEAR = 0.15;				   // quarters: a line that begins or ends so near the edge of a note goes to it
		constexpr double REACH = 24.0;				   // semitones around its key

		double at(const std::vector<PitchPoint> &line, double time)
		{
			const auto next = std::lower_bound(line.begin(), line.end(), time, [](const PitchPoint &p, double t) { return p.time < t; });
			if (next == line.begin())
				return line.front().semitones;
			if (next == line.end())
				return line.back().semitones;
			const auto &from = *(next - 1);
			return from.semitones + (next->semitones - from.semitones) * (time - from.time) / std::max(EDGE, next->time - from.time);
		}
	}

	void VoiceBrush::straighten(PhraseNote &note)
	{
		note.contour.clear();
		note.brush = PhraseNote::Brush::Plain;
	}

	void VoiceBrush::lay(PhraseNote &note, double from, double to, const std::vector<GesturePoint> &points, float tolerance)
	{
		const double first = (from - note.start) / note.span(), last = (to - note.start) / note.span();
		std::vector<GesturePoint> all;
		const auto keep = [&](double share) { all.push_back({share, static_cast<float>(note.offset(note.start + share * note.span()))}); };
		if (first > EDGE)
		{
			keep(0.0);
			for (const auto &p : note.contour)
				if (p.time > EDGE && p.time < first - EDGE)
					all.push_back(p);
			keep(first - EDGE);
		}
		all.insert(all.end(), points.begin(), points.end());
		if (last < 1.0 - EDGE)
		{
			keep(last + EDGE);
			for (const auto &p : note.contour)
				if (p.time > last + EDGE && p.time < 1.0 - EDGE)
					all.push_back(p);
			keep(1.0);
		}
		note.contour = PhraseEdit::simplify(all, tolerance);
		note.brush = PhraseNote::Brush::Free;
		note.forgetDegrees();
	}

	void VoiceBrush::draw(Phrase &phrase, const std::vector<PitchPoint> &line)
	{
		if (line.size() < 2)
			return;
		for (auto &note : phrase.notes)
		{
			double from = std::max(note.start, line.front().time), to = std::min(note.end(), line.back().time);
			if (to - from < PHRASE_MIN_NOTE)
				continue;
			const double near = std::min(NEAR, 0.25 * note.length);
			from = from - note.start < near ? note.start : from;
			to = note.end() - to < near ? note.end() : to;
			std::vector<GesturePoint> points;
			const auto add = [&](double time) { points.push_back({(time - note.start) / note.span(), static_cast<float>(std::clamp(at(line, time) - note.note, -REACH, REACH))}); };
			add(from);
			for (const auto &p : line)
				if (p.time > from + EDGE && p.time < to - EDGE)
					add(p.time);
			add(to);
			lay(note, from, to, points, LINE);
		}
	}

	void VoiceBrush::shake(Phrase &phrase, double from, double to, double semitones, double rate, double secondsPerQuarter)
	{
		for (auto &note : phrase.notes)
		{
			const double first = std::max(note.start, from), last = std::min(note.end(), to), turn = 1.0 / (rate * secondsPerQuarter); // quarters
			if (last - first < PHRASE_MIN_NOTE)
				continue;
			const double turns = (last - first) / turn;
			const int count = std::max(4, static_cast<int>(std::ceil(turns * A_TURN)));
			std::vector<GesturePoint> points;
			for (int i = 0; i <= count; ++i)
			{
				const double time = first + (last - first) * i / count, seconds = (time - first) * secondsPerQuarter;
				double base = 0.0; // over one turn, what swung before is not there
				for (int k = 0; k < A_TURN; ++k)
					base += note.offset(std::clamp(time + turn * ((k + 0.5) / A_TURN - 0.5), note.start, note.end() - EDGE)) / A_TURN;
				const double comes = std::min({1.0, seconds / vocal::VIBRATO_GROWTH_SECONDS, 4.0 * (last - time) / turn}); // and goes with its last quarter of a turn
				points.push_back({(time - note.start) / note.span(), static_cast<float>(base + semitones * comes * std::sin(2.0 * PI * rate * seconds))});
			}
			lay(note, first, last, points, SHAKEN);
		}
	}
}
