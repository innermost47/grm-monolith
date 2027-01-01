// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/rolls/sung/SungTimes.h"
#include <algorithm>
#include "core/player/speech/Utterance.h"

namespace instrument
{
	namespace
	{
		using Part = SungSound::Part;

		class Writer
		{
		public:
			Writer(std::vector<SungSound> &all, double secondsPerQuarter) : out(all), tempo(secondsPerQuarter) {}

			double put(std::size_t note, Part part, const Syllable::Group &group, int first, double at, double share)
			{
				for (int i = first; i < Syllable::MOST && group[static_cast<std::size_t>(i)].which >= 0; ++i)
				{
					const auto &sound = group[static_cast<std::size_t>(i)];
					const double length = share * Utterance::lengthOf(sound) / tempo;
					out.push_back({note, part, i, sound.which, false, at, length});
					at += length;
				}
				return at;
			}
			double shut(std::size_t note, const Syllable &said, double at, double share) { return put(note, Part::After, said.after, 0, put(note, Part::Vowel, said.vowels, 1, at, share), share); }

		private:
			std::vector<SungSound> &out;
			const double tempo;
		};
	}

	Syllable SungTimes::saidBy(const Phrase &phrase, const PhraseNote &note)
	{
		if (!note.word.holds)
			return note.word.sounds;
		auto at = std::lower_bound(phrase.notes.begin(), phrase.notes.end(), note.start, [](const PhraseNote &n, double t) { return n.start < t; });
		while (at != phrase.notes.begin() && (--at)->word.holds)
			;
		Syllable vowel;
		if (at != phrase.notes.end() && !at->word.holds)
			vowel.vowels = at->word.sounds.vowels;
		vowel.after = note.word.sounds.after; // what ends the word may be said on the last of its notes
		return vowel;
	}

	std::vector<SungSound> SungTimes::of(const Phrase &phrase, double secondsPerQuarter)
	{
		std::vector<SungSound> out;
		Writer write(out, secondsPerQuarter);
		Syllable said; // of the note before
		std::size_t whose = 0;
		double left = -1.0, begun = 0.0; // the note before: its end, and its vowel
		bool singing = false;
		for (std::size_t i = 0; i < phrase.notes.size(); ++i)
		{
			const auto &note = phrase.notes[i];
			const bool joined = singing && left >= note.start - TOUCH, holds = joined && note.word.holds;
			const Syllable own = saidBy(phrase, note);
			if (singing && !holds)
			{
				const double wanted = Utterance::before(own, joined ? &said : nullptr) / secondsPerQuarter, room = std::max(0.0, note.start - (joined ? begun : left));
				const double share = wanted > room ? std::max(Utterance::LEAST, room / wanted) : 1.0;
				double at = note.start - wanted * share;
				if (!joined)
					write.shut(whose, said, left, 1.0);
				else
				{
					out.back().length = std::max(0.0, std::min(out.back().end(), at) - out.back().start);
					at = write.shut(whose, said, at, share);
				}
				write.put(i, Part::Before, own.before, 0, at, share);
			}
			else if (!holds)
				write.put(i, Part::Before, own.before, 0, note.start - Utterance::before(own) / secondsPerQuarter, 1.0);
			if (holds && own.after[0].which >= 0)
				said.after = own.after;
			if (holds)
				out.back().length = std::max(0.0, std::min(out.back().end(), note.start) - out.back().start);
			else
			{
				said = own;
				whose = i;
				begun = note.start;
			}
			out.push_back({i, Part::Vowel, 0, holds ? said.vowels[0].which : own.vowels[0].which, holds, note.start, note.length});
			left = note.end();
			singing = true;
		}
		if (singing)
			write.shut(whose, said, left, 1.0);
		return out;
	}
}
