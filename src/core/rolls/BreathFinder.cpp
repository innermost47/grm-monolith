// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/rolls/BreathFinder.h"
#include <algorithm>
#include <cmath>
#include "core/rolls/BreathMarks.h"
#include "core/winds/AirForecast.h"

namespace instrument
{
	BreathFinder::Place BreathFinder::atAnEnd(const Phrase &phrase, double before, double last, double bar, double seconds)
	{
		const double usual = BreathMarks::USUAL / seconds, soonest = last + SINCE / seconds;
		Place best;
		for (std::size_t i = 0; i < phrase.notes.size() && phrase.notes[i].start < before; ++i)
		{
			const double end = phrase.reach[i]; // of all that sounds so far
			if (i + 1 < phrase.notes.size() && phrase.notes[i + 1].start < end - PHRASE_MIN_NOTE)
				continue; // the next one is tied to it
			const double next = i + 1 < phrase.notes.size() ? phrase.notes[i + 1].start : phrase.length;
			const double ready = std::min(next, end + usual); // they are back for the next note
			if (end <= soonest || ready > before + usual)
				continue;
			const double start = std::max(ready - usual, end - OF_NOTE * phrase.notes[i].length);
			const double off = std::abs(ready - bar * std::round(ready / bar));
			const double now = std::min(phrase.notes[i].length, bar) + (next - end > PHRASE_MIN_NOTE ? 0.5 * bar : 0.0) + (off < PHRASE_MIN_NOTE ? 0.5 * bar : 0.0) + 0.25 * (end - last);
			if (ready - start > PHRASE_MIN_NOTE && now > best.worth && BreathMarks::at(phrase.breaths, 0.5 * (start + ready)) == nullptr)
				best = {{start, ready - start}, now};
		}
		return best;
	}

	int BreathFinder::place(Phrase &phrase, const BodyModuleParams &sound, double bar, double seconds)
	{
		const AirForecast forecast(phrase, sound, bar, seconds); // it reads the phrase as it is changed
		int written = 0;
		for (; written < MOST; ++written)
		{
			const double gasp = forecast.firstGasp();
			if (!std::isfinite(gasp))
				break;
			const bool second = phrase.looping() && gasp >= phrase.loopEnd;
			const double before = second ? gasp - phrase.loopEnd + phrase.loopStart : gasp;
			double last = second ? phrase.loopStart : 0.0;
			for (const auto &one : phrase.breaths)
				if (one.end() <= before)
					last = std::max(last, one.end());
			const double usual = BreathMarks::USUAL / seconds, soonest = last + SINCE / seconds;
			auto found = atAnEnd(phrase, before, last, bar, seconds);
			if (second && found.worth < 0.0) // too soon after the seam: they breathe before it, at the end of the turn that ends there
			{
				double latest = phrase.loopStart;
				for (const auto &one : phrase.breaths)
					latest = std::max(latest, one.end());
				found = atAnEnd(phrase, phrase.loopEnd, latest, bar, seconds);
			}
			auto &best = found.mark;
			if (found.worth < 0.0) // one long note: on a bar, on a beat, or where the air ends
			{
				double end = before;
				for (const double grid : {bar, 1.0})
					if (const double line = grid * std::floor(before / grid); line > soonest)
					{
						end = line;
						break;
					}
				best = {std::max(last, end - usual), 0.0};
				best.length = end - best.start;
				if (best.length < BreathMarks::LEAST)
					break; // there is no room for one more
			}
			phrase.breaths.push_back(best);
			BreathMarks::arrange(phrase.breaths);
		}
		return written;
	}
}
