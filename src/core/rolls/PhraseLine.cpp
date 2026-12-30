// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/rolls/PhraseLine.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <set>
#include "core/gestures/GestureTargets.h"
#include "core/rolls/PhraseEdit.h"

namespace instrument
{
	// Keep old sessions unchanged until their first stroke edit. Their global pitch
	// encoded the drawing in Tune coordinates, relative to the instrument at rest.
	void PhraseLine::detach(Phrase &phrase, double knob)
	{
		auto &curve = phrase.curve(LfoPitch);
		if (!phrase.legacyLine || !phrase.drone || phrase.locked[LfoPitch] || curve.empty())
			return;
		phrase.legacyLine = false;
		for (auto &n : phrase.notes)
		{
			if (!n.contour.empty())
				continue;
			n.brush = PhraseNote::Brush::Free;
			const auto add = [&](double t, float value, float bend)
			{
				n.contour.push_back({(t - n.start) / n.span(), static_cast<float>(GestureTargets::value(LfoPitch, value) - knob), bend});
			};
			add(n.start, Phrase::valueAt(curve, n.start, false), 0.0f);
			for (const auto &point : curve)
				if (point.time >= n.start && point.time <= n.end())
					add(point.time, point.value, point.bend);
			add(n.end(), Phrase::valueAt(curve, n.end(), false), 0.0f);
		}
		curve.clear();
	}

	int PhraseLine::nearest(double pitch, const MusicalScale &scale, int root)
	{
		const int centre = std::clamp(static_cast<int>(std::lround(pitch)), SEQ_NOTE_MIN, SEQ_NOTE_MAX);
		for (int distance = 0; distance <= OCTAVE_SEMITONES; ++distance)
		{
			const int towards = pitch < centre ? -distance : distance;
			for (const int key : {centre + towards, centre - towards})
				if (key >= SEQ_NOTE_MIN && key <= SEQ_NOTE_MAX && scale.has(key - root))
					return key;
		}
		return centre;
	}

	// Keep the original octave and relative degree even if a smaller scale
	// temporarily maps several steps to the same key.
	void PhraseLine::tune(Phrase &phrase, const MusicalScale &scale, int root)
	{
		std::array<int, OCTAVE_SEMITONES> keys{}, ranks{};
		int count = 0;
		for (int i = 0; i < OCTAVE_SEMITONES; ++i)
			if (scale.has(i))
			{
				keys[count] = i;
				ranks[i] = count++;
			}
		if (count == 0)
			return;
		const auto degree = [&](double pitch)
		{
			const int key = nearest(pitch, scale, root) - root;
			return key / OCTAVE_SEMITONES * count + ranks[key % OCTAVE_SEMITONES];
		};
		const auto tuneNote = [&](PhraseNote &n)
		{
			if (n.degreesPerOctave <= 0 || n.degrees.size() != n.contour.size() + 1)
			{
				n.degreesPerOctave = count;
				n.degrees = {degree(n.note)};
				for (const auto &point : n.contour)
					n.degrees.push_back(degree(n.note + point.value));
			}
			const auto keyAt = [&](int d)
			{
				const int rank = std::min(count - 1, ((d % n.degreesPerOctave) * count + n.degreesPerOctave / 2) / n.degreesPerOctave);
				const int pitch = root + d / n.degreesPerOctave * OCTAVE_SEMITONES + keys[rank];
				return nearest(pitch, scale, root);
			};
			n.note = keyAt(n.degrees.front());
			for (std::size_t i = 0; i < n.contour.size(); ++i)
				n.contour[i].value = static_cast<float>(keyAt(n.degrees[i + 1]) - n.note);
			if (n.brush == PhraseNote::Brush::Free)
				n.brush = PhraseNote::Brush::Legato;
		};
		for (auto &n : phrase.notes)
			tuneNote(n);
		for (auto &n : phrase.hiddenNotes)
			tuneNote(n);
	}

	void PhraseLine::harmonize(Phrase &phrase, const MusicalScale &scale, int root)
	{
		phrase.ensemble.reset();
		if (std::none_of(phrase.notes.begin(), phrase.notes.end(), [](const auto &n) { return n.harmony != 0; }))
			return;
		const int count = scale.count();
		if (!count)
			return;
		auto expanded = std::make_shared<Phrase>(phrase);
		// A real finger already attacking the same key takes precedence.
		std::set<std::pair<double, int>> attacks;
		for (const auto &note : phrase.notes)
			attacks.emplace(note.start, note.note);
		// Keep the relative interval when the scale gains or loses degrees.
		// The octave always closes the cycle, including on a pentatonic scale.
		for (const auto &source : phrase.notes)
		{
			if (!source.harmony)
				continue;
			int high = source.note;
			for (const auto &point : source.contour)
				high = std::max(high, source.note + static_cast<int>(std::lround(point.value)));
			for (int interval = 2; interval <= 8; ++interval)
			{
				if (!(source.harmony & (1u << interval)))
					continue;
				const int steps = std::max(1, static_cast<int>(std::lround((interval - 1) * count / 7.0)));
				const auto lift = [&](int pitch)
				{
					for (int i = 0; i < steps; ++i)
						do { ++pitch; } while (!scale.has(pitch - root));
					return pitch;
				};
				const int shift = lift(high) > SEQ_NOTE_MAX ? OCTAVE_SEMITONES : 0;
				const int target = lift(source.note) - shift;
				if (target < SEQ_NOTE_MIN || target > SEQ_NOTE_MAX || !attacks.emplace(source.start, target).second)
					continue;
				auto &voice = expanded->notes.emplace_back(source);
				voice.ink.clear();
				voice.forgetDegrees();
				voice.harmony = 0;
				voice.companion = true;
				voice.note = target;
				for (auto &point : voice.contour)
				{
					const int pitch = lift(source.note + static_cast<int>(std::lround(point.value))) - shift;
					point.value = static_cast<float>(std::clamp(pitch, SEQ_NOTE_MIN, SEQ_NOTE_MAX) - target);
				}
			}
		}
		expanded->arrange();
		PhraseEdit::protectNotes(phrase, *expanded);
		phrase.ensemble = std::move(expanded);
	}

	PhraseNote PhraseLine::dab(double start, double span, double step, int key, float velocity, bool detached)
	{
		PhraseNote n{start, detached ? std::min(span, step * GATE) : span, key, velocity};
		n.brush = detached ? PhraseNote::Brush::Staccato : PhraseNote::Brush::Legato;
		if (!detached)
			n.contour.push_back({0.0, 0.0f});
		return n;
	}

	bool PhraseLine::join(PhraseNote &previous, const PhraseNote &next)
	{
		if (previous.brush != PhraseNote::Brush::Legato || next.brush != previous.brush ||
			std::abs(previous.end() - next.start) > TOUCHING || next.tied)
			return false;
		const double length = next.end() - previous.start;
		for (auto &point : previous.contour)
			point.time *= previous.length / length;
		for (const auto &point : next.contour)
			previous.contour.push_back({(previous.length + point.time * next.length) / length, static_cast<float>(next.note - previous.note) + point.value});
		previous.length = length;
		if (!previous.degrees.empty() && !next.degrees.empty() && previous.degreesPerOctave == next.degreesPerOctave)
			previous.degrees.insert(previous.degrees.end(), next.degrees.begin() + 1, next.degrees.end());
		else
			previous.forgetDegrees();
		return true;
	}

	void PhraseLine::trace(Phrase &phrase, const std::vector<InkPoint> &path, double step, const MusicalScale &scale, int root, bool flow)
	{
		if (path.empty() || !(step > 0.0))
			return;
		const auto first = phrase.notes.size();
		Line line;
		line.reserve(path.size());
		const auto &origin = path.front();
		line.push_back({origin.quarter, origin.pitch});
		if (flow && path.size() > 1)
		{
			// Accumulate arc length in grid cells. A pause stretches its own segment
			// without ever changing the start or moving a later sample backwards.
			double travel = 0.0, left = origin.quarter, right = left;
			for (std::size_t i = 1; i < path.size(); ++i)
			{
				const auto &a = path[i - 1], &b = path[i];
				const double distance = std::hypot((b.quarter - a.quarter) / step, b.pitch - a.pitch);
				travel += distance + std::sqrt(std::max(0.0, b.elapsed - a.elapsed));
				line.push_back({travel, b.pitch});
				left = std::min(left, b.quarter);
				right = std::max(right, b.quarter);
			}
			const double start = std::floor(origin.quarter / step + TOUCHING) * step;
			const double width = std::max(right - left, std::min(travel, static_cast<double>(OCTAVE_SEMITONES)) * step);
			const double span = std::max(0.0, std::min(phrase.length - start, std::max(2.0 * step, std::ceil(width / step) * step)) - step);
			line.front().time = start;
			for (std::size_t i = 1; i < line.size(); ++i)
				line[i].time = start + span * line[i].time / std::max(TOUCHING, travel);
			line.push_back({start + span + step, path.back().pitch});
			draw(phrase, line, step, scale, root);
		}
		else
		{
			// Each reversal starts a simultaneous branch. A vertical stroke has
			// no preferred order in score time, so give each crossed degree a voice.
			int direction = 0;
			const auto flush = [&]
			{
				if (direction < 0)
					std::reverse(line.begin(), line.end());
				if (direction == 0 && line.size() > 1)
				{
					const auto limits = std::minmax_element(line.begin(), line.end(), [](const auto &a, const auto &b) { return a.semitones < b.semitones; });
					const int low = nearest(limits.first->semitones, scale, root), high = nearest(limits.second->semitones, scale, root);
					for (int k = low; k <= high; ++k)
						if (scale.has(k - root))
							draw(phrase, {{line.front().time, static_cast<double>(k)}}, step, scale, root);
				}
				else
					draw(phrase, line, step, scale, root);
			};
			for (std::size_t i = 1; i < path.size(); ++i)
			{
				const auto &a = path[i - 1], &b = path[i];
				const int sign = (b.quarter > a.quarter) - (b.quarter < a.quarter);
				if (direction != sign && line.size() > 1)
				{
					flush();
					line = {{a.quarter, a.pitch}};
				}
				direction = sign;
				line.push_back({b.quarter, b.pitch});
			}
			flush();
		}
		if (first == phrase.notes.size())
			return;
		int id = 1;
		const auto reserve = [&](const auto &notes)
		{
			for (const auto &n : notes)
				if (n.strokeId >= id && n.strokeId < std::numeric_limits<int>::max())
					id = n.strokeId + 1;
		};
		reserve(phrase.notes);
		reserve(phrase.hiddenNotes);
		phrase.notes[first].ink = path;
		for (auto i = first; i < phrase.notes.size(); ++i)
		{
			phrase.notes[i].strokeId = id;
			phrase.notes[i].flow = flow;
		}
	}

	void PhraseLine::draw(Phrase &phrase, const Line &line, double step, const MusicalScale &scale, int root)
	{
		if (line.empty() || !(step > 0.0))
			return;
		const bool click = line.size() == 1;
		const bool grid = phrase.paint || click;
		const double first = std::clamp(line.front().time, 0.0, std::max(0.0, phrase.length - PHRASE_MIN_NOTE));
		const double start = grid ? std::floor(first / step + TOUCHING) * step : first;
		const double stop = click ? start + step : phrase.paint ? std::max(start + step, std::ceil(line.back().time / step - TOUCHING) * step) : line.back().time;
		const double end = std::min(phrase.length, stop);
		if (end <= start)
			return;
		Phrase::Curve path;
		for (const auto &point : line)
			path.push_back({point.time, static_cast<float>(std::clamp(point.semitones, 0.0, 127.0))});
		const auto at = [&](double time) { return nearest(Phrase::valueAt(path, time, false), scale, root); };
		const int base = phrase.paint ? at(start) : std::clamp(static_cast<int>(std::lround(path.front().value)), SEQ_NOTE_MIN, SEQ_NOTE_MAX);
		PhraseNote note{start, end - start, base, SEQ_DEFAULT_VELOCITY};
		if (phrase.paint)
		{
			if (!phrase.detached)
				note = dab(start, end - start, step, base, note.velocity, false);
			for (int i = 0; start + i * step < end - TOUCHING; ++i)
			{
				const double time = start + i * step;
				const int key = at(time);
				if (phrase.detached)
					phrase.notes.push_back(dab(time, end - time, step, key, note.velocity, true));
				else if (note.contour.empty() || note.contour.back().value != key - base)
					note.contour.push_back({(time - start) / note.length, static_cast<float>(key - base)});
			}
			if (phrase.detached)
				return;
		}
		else
		{
			note.brush = PhraseNote::Brush::Free;
			for (const auto &point : PhraseEdit::simplify(path, TOLERANCE))
				note.contour.push_back({click ? 0.0 : std::clamp((point.time - start) / note.length, 0.0, 1.0), point.value - static_cast<float>(base)});
			if (click)
				note.contour.push_back({1.0, note.contour.front().value});
		}
		phrase.notes.push_back(std::move(note));
	}

	void PhraseLine::hold(Phrase &phrase, int note, float velocity)
	{
		phrase.notes = {{0.0, phrase.length, note, velocity}};
		phrase.arrange();
	}

	double PhraseLine::pitchAt(const Phrase &phrase, const PhraseNote &note, double time, double knob)
	{
		const auto &curve = phrase.curve(LfoPitch);
		return note.note + note.offset(time) + (curve.empty() ? 0.0 : GestureTargets::value(LfoPitch, Phrase::valueAt(curve, time, false)) - knob);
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
