// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/tuning/MusicalScales.h"
#include <algorithm>
#include <initializer_list>
#include "core/strings/sympathetic/TarabConstants.hpp"

namespace instrument
{
	namespace
	{
		constexpr const char *USUAL = "Minor pentatonic";

		struct Mode
		{
			const char *name, *shortName;
		};

		unsigned maskOf(std::initializer_list<int> degrees)
		{
			unsigned mask = 0;
			for (const int d : degrees)
				mask |= 1u << d;
			return mask;
		}

		// Its modes, each one from the next of its notes.
		void addModes(std::vector<MusicalScale> &into, const char *family, std::initializer_list<int> degrees, std::initializer_list<Mode> names)
		{
			auto root = degrees.begin();
			for (const auto &mode : names)
			{
				unsigned mask = 0;
				for (const int d : degrees)
					mask |= 1u << ((d - *root + OCTAVE_SEMITONES) % OCTAVE_SEMITONES);
				into.push_back({mode.name, mode.shortName, family, mask});
				++root;
			}
		}

		std::vector<MusicalScale> build()
		{
			std::vector<MusicalScale> all;
			addModes(all, "Major and its modes", {0, 2, 4, 5, 7, 9, 11}, {{"Major (Ionian)", "Major"}, {"Dorian", "Dorian"}, {"Phrygian", "Phrygian"}, {"Lydian", "Lydian"},
				{"Mixolydian", "Mixolyd."}, {"Minor (Aeolian)", "Minor"}, {"Locrian", "Locrian"}});
			addModes(all, "Harmonic minor and its modes", {0, 2, 3, 5, 7, 8, 11}, {{"Harmonic minor", "Harm. min"}, {"Locrian natural 6", "Locrian 6"}, {"Ionian sharp 5", "Ionian #5"},
				{"Ukrainian Dorian", "Ukrainian"}, {"Phrygian dominant", "Phryg. dom"}, {"Lydian sharp 2", "Lydian #2"}, {"Ultralocrian", "Ultraloc."}});
			addModes(all, "Melodic minor and its modes", {0, 2, 3, 5, 7, 9, 11}, {{"Melodic minor", "Mel. min"}, {"Dorian flat 2", "Dorian b2"}, {"Lydian augmented", "Lydian aug"},
				{"Lydian dominant", "Lydian dom"}, {"Mixolydian flat 6", "Mixo. b6"}, {"Locrian natural 2", "Locrian 2"}, {"Altered", "Altered"}});
			addModes(all, "Pentatonic", {0, 2, 4, 7, 9}, {{"Major pentatonic", "Maj. pent"}, {"Suspended pentatonic", "Sus. pent"}, {"Man Gong", "Man Gong"}, {"Ritusen", "Ritusen"}, {USUAL, "Min. pent"}});
			const char *others = "Others";
			all.push_back({"Blues", "Blues", others, maskOf({0, 3, 5, 6, 7, 10})});
			all.push_back({"Double harmonic", "Dbl harm.", others, maskOf({0, 1, 4, 5, 7, 8, 11})});
			all.push_back({"Hungarian minor", "Hungarian", others, maskOf({0, 2, 3, 6, 7, 8, 11})});
			all.push_back({"Hirajoshi", "Hirajoshi", others, maskOf({0, 2, 3, 7, 8})});
			all.push_back({"Miyako-bushi", "Miyako", others, maskOf({0, 1, 5, 7, 8})});
			all.push_back({"Whole tone", "Whole tone", others, maskOf({0, 2, 4, 6, 8, 10})});
			all.push_back({"Diminished", "Dimin.", others, maskOf({0, 2, 3, 5, 6, 8, 9, 11})});
			for (int raga = 0; raga < tarab::RAGA_COUNT; ++raga)
			{
				unsigned mask = 0;
				for (const int d : tarab::DEGREES[raga])
					mask |= d >= 0 ? 1u << d : 0u;
				const std::string name = tarab::RAGAS[raga];
				all.push_back({name, name.substr(0, name.find(' ')), "Ragas", mask});
			}
			return all;
		}
	}

	const std::vector<MusicalScale> &MusicalScales::all()
	{
		static const auto scales = build();
		return scales;
	}

	int MusicalScales::find(const std::string &name)
	{
		const auto &scales = all();
		const auto found = std::find_if(scales.begin(), scales.end(), [&](const MusicalScale &one) { return one.name == name; });
		return found != scales.end() ? static_cast<int>(found - scales.begin()) : name == USUAL ? 0 : usual();
	}

	int MusicalScales::usual()
	{
		static const int index = find(USUAL);
		return index;
	}
}
