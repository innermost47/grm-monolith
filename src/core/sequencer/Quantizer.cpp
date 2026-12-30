// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/sequencer/Quantizer.h"
#include <algorithm>
#include <cmath>
#include <iterator>
#include <utility>

namespace instrument
{
	namespace
	{
		constexpr double TOUCHING = 1e-9; // quarter notes
		bool same(double a, double b) { return std::abs(a - b) < TOUCHING; }
	}

	// Time stretches between two notes, so that an end keeps its place among them: what slid still slides, what was apart
	// stays apart. The loop does not move.
	class Quantizer::Stretch
	{
	public:
		explicit Stretch(const Phrase &of) : phrase(of), to(of.quantize)
		{
			for (const auto &note : phrase.notes)
				if (!note.placed)
					places.emplace_back(note.start, start(note));
			if (phrase.looping())
			{
				places.emplace_back(phrase.loopStart, phrase.loopStart);
				places.emplace_back(phrase.loopEnd, phrase.loopEnd);
			}
			std::sort(places.begin(), places.end());
		}

		double start(const PhraseNote &note) const { return note.tied ? note.start : fitted(to, note.start); }

		double end(const PhraseNote &note) const
		{
			const double from = start(note), played = note.end();
			const bool seam = phrase.looping() && same(played, phrase.loopEnd);
			const double until = to.ends && !seam ? fitted(to, played) : stretched(played);
			return until > from + TOUCHING ? until : from + (to.ends ? to.division() : PHRASE_MIN_NOTE);
		}

	private:
		double stretched(double time) const
		{
			const auto next = std::upper_bound(places.begin(), places.end(), time, [](double t, const auto &place) { return t < place.first; });
			const auto &before = *std::prev(next); // the note that ends is one of them
			if (next == places.end())
				return before.second + time - before.first;
			return before.second + (time - before.first) / (next->first - before.first) * (next->second - before.second);
		}

		const Phrase &phrase;
		const Quantize &to;
		std::vector<std::pair<double, double>> places; // where each note was played, where it goes
	};

	double Quantizer::nearest(const Quantize &to, double time)
	{
		const double division = to.division();
		if (to.triplets || to.swing <= Quantize::STRAIGHT)
			return std::round(time / division) * division;
		const double pair = 2.0 * division, first = std::floor(time / pair) * pair;
		double found = first;
		for (const double place : {first + pair * to.swing, first + pair})
			if (std::abs(place - time) < std::abs(found - time))
				found = place;
		return found;
	}

	bool Quantizer::isSame(const PhraseNote &a, const PhraseNote &b)
	{
		return a.note == b.note && a.velocity == b.velocity && same(a.start + a.drift, b.start + b.drift) && same(a.length + a.held, b.length + b.held);
	}

	double Quantizer::reach(const Quantize &to)
	{
		if (!to.on())
			return 0.0;
		// Half the widest gap of the grid, then one division for a note that would have no length left.
		return to.division() * (static_cast<double>(to.triplets ? Quantize::STRAIGHT : to.swing) + (to.ends ? 1.0 : 0.0)) + PHRASE_MIN_NOTE;
	}

	template <class Which>
	void Quantizer::release(Phrase &phrase, Which which, bool placed)
	{
		Phrase::Notes tails; // what was held across the end of the loop is written in two notes
		for (auto &note : phrase.notes)
		{
			if (!which(note))
				continue;
			const double start = note.start + note.drift, length = note.length + note.held;
			if (const double room = phrase.loopEnd - start; turned(phrase, note) && length > room + TOUCHING && room > 0.0)
			{
				auto tail = note;
				tail.start = phrase.loopStart;
				tail.length = length - room;
				tail.drift = tail.held = 0.0;
				tail.tied = true;
				tail.placed = placed;
				tails.push_back(tail);
				note.length = room;
			}
			else
				note.length = length;
			if (start >= 0.0 && start < phrase.length)
				note.start = start;
			note.length = std::min(note.length, phrase.length - note.start);
			note.drift = note.held = 0.0;
			note.placed = placed;
		}
		phrase.notes.insert(phrase.notes.end(), tails.begin(), tails.end());
	}

	void Quantizer::asPlayed(Phrase &phrase)
	{
		release(phrase, [](const PhraseNote &note) { return !note.placed; }, false);
	}

	void Quantizer::hold(Phrase &phrase, const Phrase::Notes &notes, bool toGrid)
	{
		release(phrase, [&notes](const PhraseNote &note) { return std::find(notes.begin(), notes.end(), note) != notes.end(); }, !toGrid);
		fit(phrase);
	}

	void Quantizer::fit(Phrase &phrase)
	{
		if (phrase.drone)
			return;
		asPlayed(phrase);
		if (!phrase.quantize.on() || phrase.notes.empty())
			return;

		const Phrase played = phrase;
		const Stretch stretch(played);
		std::vector<bool> gone(played.notes.size(), false);
		for (std::size_t i = 0; i < played.notes.size(); ++i)
		{
			const auto &was = played.notes[i];
			if (was.placed || gone[i])
				continue;
			double from = stretch.start(was), until = stretch.end(was), length = was.length;
			if (played.looping() && was.start < played.loopEnd && from >= played.loopEnd - TOUCHING)
			{
				until += played.loopStart - from;
				from = played.loopStart;
				// It goes on in the next turn: one note again.
				for (std::size_t j = 0; j < played.notes.size() && same(was.end(), played.loopEnd); ++j)
					if (const auto &tail = played.notes[j]; tail.tied && !tail.placed && tail.note == was.note && same(tail.start, played.loopStart))
					{
						until = stretch.end(tail);
						length += tail.length;
						gone[j] = true;
					}
			}
			if (from >= played.length - TOUCHING) // no place there
				continue;
			auto &note = phrase.notes[i];
			note.start = from;
			note.length = std::min(until, played.length) - from;
			note.drift = was.start - note.start;
			note.held = length - note.length;
		}
		std::size_t i = 0;
		phrase.notes.erase(std::remove_if(phrase.notes.begin(), phrase.notes.end(), [&](const auto &) { return gone[i++]; }), phrase.notes.end());
	}
}
