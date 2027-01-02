// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/spelling/FrenchSpelling.h"
#include <algorithm>
#include <iterator>
#include "core/player/spelling/LetterRules.h"
#include "core/player/speech/SpokenSounds.h"

namespace instrument
{
	namespace
	{
		constexpr LetterRules::Word WORDS[] = {
			{"es", "E"}, {"est", "E"}, {"et", "e"}, {"femme", "f a m"}, {"femmes", "f a m"}, {"mon|sieur", "m @|s j 2"}, {"mes|sieurs", "m e|s j 2"},
			{"sept", "s E t"}, {"huit", "H i t"}, {"six", "s i s"}, {"dix", "d i s"}, {"vingt", "v e~"}, {"fils", "f i s"}, {"eu", "y"}, {"eut", "y"},
			{"aout", "u t"}, {"pa|ys", "p E|i"}, {"se|cond", "s @|g o~"}, {"se|conde", "s @|g o~ d"}, {"oi|gnon", "O|J o~"}, {"tran|quille", "t R a~|k i l"},
			{"gen|til", "Z a~|t i"}, {"hier", "j E R"}, {"hi|ver", "i|v E R"}, {"en|fer", "a~|f E R"}, {"a|mer", "a|m E R"}, {"su|per", "s y|p E R"},
			{"can|cer", "k a~|s E R"}, {"donc", "d o~ k"}, {"sens", "s a~ s"}, {"au|tomne", "o|t O n"}, {"au|jourd'|hui", "o|Z u R|d H i"}, {"os", "O s"},
			{"bus", "b y s"}, {"doigt", "d w a"}, {"doigts", "d w a"}, {"clef", "k l e"}, {"net", "n E t"}, {"blues", "b l u z"}, {"jazz", "d Z a z"},
			{"punk", "p 9 n k"}, {"club", "k l 9 b"}, {"yeux", "j 2"}, {"al|bum", "a l|b O m"}, {"out|il", "u t|i"}, {"jus|que", "Z y s|k @"},
			{"puis|que", "p H i s|k @"}, {"a|mour", "a|m u R"}, {"mars", "m a R s"}, {"ours", "u R s"}, {"tiens", "t j e~"}, {"chez", "S e"}, {"nez", "n e"},
			{"a|ssez", "a|s e"}, {"fier", "f j E R"}, {"choeur", "k 9 R"}, {"or|ches|tre", "O R|k E s|t R @"}, {"quand", "k a~"}, {"as", "a"}, {"ai", "e"},
			{"y", "i"}, {"les", "l e"}, {"temps", "t a~"}, {"mai", "m E"}, {"vrai", "v R E"}, {"quai", "k e"}, {"pia|no", "p j a|n o"}, {"rythme", "R i t m"},
			{"tam|bour", "t a~|b u R"}, {"didge|ri|doo", "d i d Z|R i|d u"}};
		constexpr LetterRules::Rule LETTERS[] = {
			{"", "aient", "_", "E"}, {"", "aill", "V", "a j"}, {"", "ail", "S", "a j"}, {"", "ain", "N", "e~"}, {"", "aim", "N", "e~"}, {"", "ai", "_", "e"},
			{"", "ai", "", "E"}, {"", "ay", "V", "E j"}, {"", "ay", "", "E"}, {"", "au", "", "o"}, {"", "an", "N", "a~"}, {"", "am", "N", "a~"},
			{"", "a", "", "a"}, {"", "bb", "", "b"}, {"m", "b", "S", ""}, {"", "b", "", "b"}, {"", "chr", "", "k R"}, {"", "ch", "", "S"}, {"", "cc", "E", "k s"},
			{"", "cc", "", "k"}, {"", "cqu", "", "k"}, {"", "ck", "", "k"}, {"", "c", "E '", "s"}, {"n", "c", "S", ""}, {"", "c", "", "k"}, {"", "3", "", "s"},
			{"", "dd", "", "d"}, {"", "d", "S", ""}, {"", "d", "", "d"}, {"", "eau", "", "o"}, {"", "ein", "N", "e~"}, {"", "eill", "V", "E j"},
			{"", "eil", "S", "E j"}, {"", "ei", "", "E"}, {"", "ey", "", "E"}, {"", "euill", "V", "9 j"}, {"", "euil", "S", "9 j"},
			{"", "eu", "r l f v n bl gl pl", "9"}, {"", "eu", "", "2"}, {"ai oi 2r iss nn rl ch tt iv ag ng vr", "ent", "_", ""}, {"ill", "ent", "_", ""},
			{"_", "emm", "", "a~ m"}, {"_", "enn", "u", "a~ n"}, {"", "e", "mment_", "a"}, {"_vi _ti evi onti eti inti outi", "en", "N", "e~"},
			{"i", "en", "t_ ts_ c", "a~"}, {"i 1", "en", "N", "e~"}, {"", "en", "N", "a~"}, {"", "em", "N", "a~"}, {"V*", "er", "S", "e"}, {"", "et", "S", "E"},
			{"", "ez", "_", "e"}, {"_qu", "e", "_", "@"}, {"_*", "es", "_", "e"}, {"_qu", "es", "_", "E"}, {"V V*", "e", "S", ""}, {"g", "e", "a o", ""},
			{"_d _r", "e", "ss", "@"}, {"", "e", "ll tt ss nn rr ff pp cc mm zz x", "E"}, {"", "e", "rC lC sC", "E"},
			{"", "e", "c_ f_ l_ r_ ls_ rs_ fs_ cs_", "E"}, {"", "e", "Cl Cr Ch gn", "@"}, {"", "e", "CC", "E"}, {"", "e", "", "@"}, {"", "1", "", "e"},
			{"", "2", "", "E"}, {"", "6il", "", "9 j"}, {"", "6u", "r l f v", "9"}, {"", "6u", "", "2"}, {"", "6", "", "9"}, {"", "ff", "", "f"},
			{"", "f", "", "f"}, {"", "gn", "", "J"}, {"", "ge", "a o", "Z"}, {"", "gu", "E '", "g"}, {"", "gg", "", "g"}, {"", "g", "E", "Z"},
			{"n r ou", "g", "S t", ""}, {"", "g", "", "g"}, {"", "h", "", ""}, {"gu qu", "ill", "V", "i j"}, {"V", "ill", "V", "j"}, {"_v _m", "ill", "", "i l"},
			{"", "ill", "V", "i j"}, {"V", "il", "S", "j"}, {"", "in", "N", "e~"}, {"", "im", "N", "e~"},
			{"br cr dr fr gr pr tr vr bl cl fl gl pl", "i", "F", "i"}, {"br cr dr fr gr pr tr vr bl cl fl gl pl", "i", "V", "i j"}, {"", "i", "F", "i"},
			{"", "i", "V", "j"}, {"", "i", "", "i"}, {"", "7", "", "i"}, {"", "j", "", "Z"}, {"", "k", "", "k"}, {"", "ll", "", "l"}, {"", "l", "", "l"},
			{"", "mm", "", "m"}, {"", "m", "", "m"}, {"", "nn", "", "n"}, {"", "n", "", "n"}, {"", "oeu", "r l f v", "9"}, {"", "oeu", "", "2"},
			{"", "oin", "N", "w e~"}, {"", "oy", "V", "w a j"}, {"", "oi", "", "w a"}, {"", "oo", "", "u"}, {"", "ou", "F ill", "u"}, {"", "ou", "V", "w"},
			{"", "ou", "", "u"}, {"", "on", "N", "o~"}, {"", "om", "N", "o~"}, {"", "o", "_ t_ s_ ts_ p_ sV", "o"}, {"", "o", "", "O"}, {"", "5", "", "o"},
			{"", "ph", "", "f"}, {"", "pp", "", "p"}, {"", "p", "S", ""}, {"m", "p", "t", ""}, {"", "p", "", "p"}, {"", "qu", "", "k"}, {"", "q", "", "k"},
			{"", "rr", "", "R"}, {"", "r", "", "R"}, {"", "sch", "", "S"}, {"", "sh", "", "S"}, {"", "ss", "", "s"}, {"", "sc", "E", "s"}, {"V", "s", "V", "z"},
			{"", "s", "_", ""}, {"", "s", "", "s"}, {"", "tt", "", "t"}, {"", "th", "", "t"}, {"s", "ti", "on", "t j"}, {"", "ti", "on", "s j"},
			{"a", "ti", "en", "s j"}, {"s c", "t", "_ s_", "t"}, {"", "t", "S", ""}, {"", "t", "", "t"}, {"", "ueil", "", "9 j"}, {"", "uin", "N", "H e~"},
			{"", "un", "N", "9~"}, {"parf", "um", "S", "9~"}, {"", "um", "S", "O m"}, {"", "um", "N", "9~"}, {"", "uy", "V", "H i j"},
			{"", "u", "F", "y"}, {"", "u", "V", "H"}, {"", "u", "", "y"}, {"", "v", "", "v"}, {"", "w", "", "w"}, {"_e", "x", "V", "g z"},
			{"_e", "xh", "V", "g z"}, {"", "xc", "E", "k s"}, {"", "x", "S", ""}, {"", "x", "", "k s"}, {"", "yn", "N", "e~"}, {"", "ym", "N", "e~"},
			{"", "y", "V", "j"}, {"", "y", "", "i"}, {"", "zz", "", "z"}, {"", "z", "_", ""}, {"", "z", "", "z"}};

		// What a word says of its last letter when the next one begins with a vowel.
		struct Lends { const char *word, *sound; };
		constexpr Lends LENDS[] = {{"les", "z"}, {"des", "z"}, {"mes", "z"}, {"tes", "z"}, {"ses", "z"}, {"ces", "z"}, {"nous", "z"}, {"vous", "z"}, {"ils", "z"}, {"elles", "z"}, {"aux", "z"}, {"dans", "z"}, {"sans", "z"}, {"chez", "z"}, {"deux", "z"}, {"trois", "z"},
			{"tr2s", "z"}, {"petits", "z"}, {"petites", "z"}, {"grands", "z"}, {"grandes", "z"}, {"beaux", "z"}, {"bons", "z"}, {"bonnes", "z"}, {"vieux", "z"}, {"jeunes", "z"}, {"tous", "z"},
			{"un", "n"}, {"on", "n"}, {"mon", "n"}, {"ton", "n"}, {"son", "n"}, {"en", "n"}, {"bien", "n"}, {"petit", "t"}, {"grand", "t"}, {"quand", "t"}, {"est", "t"}, {"c'est", "t"}, {"sont", "t"}};
		constexpr const char *ALONE[] = {"et", "oui", "onze", "huit", "ou7", "haut", "hauts", "haute", "h1ros", "hibou", "hasard", "honte", "hache", "hanche", "haine", "harpe", "hurle", "hurler", "hors", "huitante"};
		constexpr std::size_t BETWEEN = 3; // words, from who does it to what they do: ils ne se parlent

		bool isMany(const std::string &word) { return word == "ils" || word == "elles" || word == "qu'ils" || word == "qu'elles"; }
		// Whether the word before lends its consonant to that one: it opens on a vowel, or on a glide that was one (oiseau, huile, yeux).
		bool borrows(const std::string &word, int first)
		{
			const auto starts = [&](const char *with) { return word.rfind(with, 0) == 0; };
			return SpokenSounds::at(first).vowel || starts("oi") || starts("oua") || starts("oue") || starts("hui") || starts("hu7") || starts("yeu");
		}
	}

	void FrenchSpelling::read(std::vector<SpeltWord> &line)
	{
		static const LetterRules RULES(LETTERS, WORDS);
		for (std::size_t i = 0; i < line.size(); ++i)
		{
			auto letters = line[i].letters;
			// A reflexive verb may lead its subject. Its written -ent stays silent even without a preceding plural pronoun.
			bool many = letters.rfind("s'", 0) == 0;
			for (std::size_t k = 1; k <= std::min(i, BETWEEN); ++k)
				many |= isMany(line[i - k].letters);
			if (many && letters.size() > 4 && letters.compare(letters.size() - 3, 3, "ent") == 0)
				letters.replace(letters.size() - 2, 2, 2, LetterRules::MUTE);
			line[i].pieces = RULES.read(letters);
			// A written cut after a glide asks for a vowel on that note (di-o). A glide beside a vowel, as in "ail", stays with it.
			if (!line[i].cuts.empty())
				for (auto &piece : line[i].pieces)
				{
					const int end = piece.from + piece.length;
					if (piece.sounds.size() != 1 || !std::binary_search(line[i].cuts.begin(), line[i].cuts.end(), end))
						continue;
					auto &sound = piece.sounds.front();
					if (sound == SpokenSounds::find("j") && piece.length == 1 && letters[piece.from] == 'i')
						sound = SpokenSounds::find("i");
					else if (sound == SpokenSounds::find("\xc9\xa5") && piece.length == 1 && letters[piece.from] == 'u')
						sound = SpokenSounds::find("y");
					else if (sound == SpokenSounds::find("w") && letters.compare(piece.from, piece.length, "ou") == 0)
						sound = SpokenSounds::find("u");
				}
		}
		for (std::size_t i = 0; i + 1 < line.size(); ++i)
		{
			const auto *lends = std::find_if(std::begin(LENDS), std::end(LENDS), [&](const Lends &one) { return line[i].letters == one.word; });
			auto &next = line[i + 1];
			if (lends == std::end(LENDS) || line[i].stops || std::any_of(std::begin(ALONE), std::end(ALONE), [&](const char *one) { return next.letters == one; }))
				continue;
			const auto first = std::find_if(next.pieces.begin(), next.pieces.end(), [](const SpeltPiece &p) { return !p.sounds.empty(); });
			if (first != next.pieces.end() && borrows(next.letters, first->sounds.front()))
				first->sounds.insert(first->sounds.begin(), SpokenSounds::find(lends->sound));
		}
	}
}
