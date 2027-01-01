// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/spelling/EnglishSpelling.h"
#include <algorithm>
#include <iterator>
#include "core/player/spelling/LetterRules.h"
#include "core/player/speech/SpokenSounds.h"

namespace instrument
{
	namespace
	{
		constexpr LetterRules::Word WORDS[] = {
			{"a", "@"}, {"i", "a I"}, {"the", "D @"}, {"of", "V v"}, {"and", "{ n d"}, {"to", "t u"}, {"in", "I n"}, {"is", "I z"}, {"you", "j u"},
			{"that", "D { t"}, {"it", "I t"}, {"he", "h i"}, {"was", "w V z"}, {"for", "f O r\\"}, {"on", "A n"}, {"are", "A r\\"}, {"as", "{ z"},
			{"with", "w I D"}, {"his", "h I z"}, {"they", "D e I"}, {"at", "{ t"}, {"be", "b i"}, {"this", "D I s"}, {"have", "h { v"}, {"from", "f r\\ V m"},
			{"or", "O r\\"}, {"one", "w V n"}, {"had", "h { d"}, {"by", "b a I"}, {"word", "w 3 r\\ d"}, {"but", "b V t"}, {"not", "n A t"}, {"what", "w V t"},
			{"all", "O l"}, {"were", "w 3 r\\"}, {"we", "w i"}, {"when", "w E n"}, {"your", "j O r\\"}, {"can", "k { n"}, {"said", "s E d"}, {"there", "D E r\\"},
			{"their", "D E r\\"}, {"use", "j u z"}, {"each", "i t S"}, {"which", "w I t S"}, {"she", "S i"}, {"do", "d u"}, {"how", "h a U"}, {"if", "I f"},
			{"will", "w I l"}, {"up", "V p"}, {"o|ther", "V|D @ r\\"}, {"a|bout", "@|b a U t"}, {"out", "a U t"}, {"ma|ny", "m E|n i"}, {"then", "D E n"},
			{"them", "D E m"}, {"these", "D i z"}, {"so", "s o U"}, {"some", "s V m"}, {"her", "h 3 r\\"}, {"would", "w U d"}, {"make", "m e I k"},
			{"like", "l a I k"}, {"him", "h I m"}, {"in|to", "I n|t u"}, {"time", "t a I m"}, {"has", "h { z"}, {"look", "l U k"}, {"two", "t u"},
			{"more", "m O r\\"}, {"go", "g o U"}, {"no", "n o U"}, {"way", "w e I"}, {"could", "k U d"}, {"peo|ple", "p i|p @ l"}, {"my", "m a I"},
			{"than", "D { n"}, {"been", "b I n"}, {"call", "k O l"}, {"who", "h u"}, {"its", "I t s"}, {"now", "n a U"}, {"find", "f a I n d"}, {"long", "l O N"},
			{"down", "d a U n"}, {"day", "d e I"}, {"did", "d I d"}, {"get", "g E t"}, {"come", "k V m"}, {"made", "m e I d"}, {"may", "m e I"},
			{"ne|ver", "n E|v @ r\\"}, {"e|ver", "E|v @ r\\"}, {"o|ver", "o U|v @ r\\"}, {"love", "l V v"}, {"lo|ver", "l V|v @ r\\"}, {"lo|ving", "l V|v I N"},
			{"a|bove", "@|b V v"}, {"does", "d V z"}, {"done", "d V n"}, {"none", "n V n"}, {"gone", "g O n"}, {"shoes", "S u z"}, {"eyes", "a I z"},
			{"eye", "a I"}, {"heart", "h A r\\ t"}, {"hearts", "h A r\\ t s"}, {"world", "w 3 r\\ l d"}, {"wa|ter", "w O|t @ r\\"}, {"give", "g I v"},
			{"live", "l I v"}, {"li|ving", "l I|v I N"}, {"hea|ven", "h E|v @ n"}, {"mo|ther", "m V|D @ r\\"}, {"fa|ther", "f A|D @ r\\"},
			{"bro|ther", "b r\\ V|D @ r\\"}, {"friend", "f r\\ E n d"}, {"friends", "f r\\ E n d z"}, {"where", "w E r\\"}, {"here", "h I r\\"},
			{"a|gain", "@|g E n"}, {"says", "s E z"}, {"want", "w A n t"}, {"four", "f O r\\"}, {"through", "T r\\ u"}, {"though", "D o U"}, {"thought", "T O t"},
			{"e|nough", "I|n V f"}, {"rough", "r\\ V f"}, {"tough", "t V f"}, {"laugh", "l { f"}, {"blood", "b l V d"}, {"flood", "f l V d"}, {"good", "g U d"},
			{"wood", "w U d"}, {"stood", "s t U d"}, {"foot", "f U t"}, {"put", "p U t"}, {"push", "p U S"}, {"pull", "p U l"}, {"full", "f U l"},
			{"young", "j V N"}, {"touch", "t V t S"}, {"coun|try", "k V n|t r\\ i"}, {"mo|ney", "m V|n i"}, {"ho|ney", "h V|n i"}, {"mon|key", "m V N|k i"},
			{"son", "s V n"}, {"sun", "s V n"}, {"won", "w V n"}, {"month", "m V n T"}, {"front", "f r\\ V n t"}, {"no|thing", "n V|T I N"},
			{"some|thing", "s V m|T I N"}, {"a|ny", "E|n i"}, {"move", "m u v"}, {"lose", "l u z"}, {"whose", "h u z"}, {"both", "b o U T"}, {"most", "m o U s t"},
			{"on|ly", "o U n|l i"}, {"old", "o U l d"}, {"great", "g r\\ e I t"}, {"break", "b r\\ e I k"}, {"dead", "d E d"}, {"head", "h E d"},
			{"bread", "b r\\ E d"}, {"dance", "d { n s"}, {"half", "h { f"}, {"walk", "w O k"}, {"talk", "t O k"}, {"bu|sy", "b I|z i"},
			{"pret|ty", "p r\\ I|t i"}, {"wo|man", "w U|m @ n"}, {"wo|men", "w I|m I n"}, {"us", "V s"}, {"yes", "j E s"}, {"bus", "b V s"}, {"house", "h a U s"},
			{"sure", "S U r\\"}, {"su|gar", "S U|g @ r\\"}, {"o|cean", "o U|S @ n"}, {"soul", "s o U l"}, {"know", "n o U"}, {"own", "o U n"}, {"show", "S o U"},
			{"low", "l o U"}, {"slow", "s l o U"}, {"blow", "b l o U"}, {"snow", "s n o U"}, {"grow", "g r\\ o U"}, {"flow", "f l o U"}, {"bow", "b o U"},
			{"glow", "g l o U"}, {"don't", "d o U n t"}, {"won't", "w o U n t"}, {"can't", "k { n t"}, {"i'm", "a I m"}, {"you're", "j U r\\"},
			{"we're", "w I r\\"}, {"they're", "D E r\\"}, {"ain't", "e I n t"}, {"some|bo|dy", "s V m|b @|d i"}, {"a|ny|bo|dy", "E|n i|b @|d i"},
			{"e|very", "E v|r\\ i"}, {"no|bo|dy", "n o U|b @|d i"}, {"beau|ti|ful", "b j u|t I|f @ l"}, {"ba|by", "b e I|b i"}, {"la|dy", "l e I|d i"},
			{"bo|dy", "b A|d i"}, {"be|cause", "b I|k V z"}, {"be|fore", "b I|f O r\\"}, {"be|hind", "b I|h a I n d"}, {"be|lieve", "b I|l i v"},
			{"be|low", "b I|l o U"}, {"to|night", "t @|n a I t"}, {"to|day", "t @|d e I"}, {"to|mor|row", "t @|m A|r\\ o U"}, {"to|ge|ther", "t @|g E|D @ r\\"},
			{"al|ways", "O l|w e I z"}, {"al|so", "O l|s o U"}, {"mu|sic", "m j u|z I k"}, {"voice", "v O I s"}, {"noise", "n O I z"}, {"choir", "k w a I r\\"},
			{"gi|ant", "d Z a I|@ n t"}, {"an|gel", "e I n|d Z @ l"}, {"dan|ger", "d e I n|d Z @ r\\"}, {"change", "t S e I n d Z"},
			{"strange", "s t r\\ e I n d Z"}, {"fire", "f a I r\\"}, {"hour", "a U r\\"}, {"ho|nest", "A|n I s t"}, {"is|land", "a I|l @ n d"},
			{"hun|gry", "h V N|g r\\ i"}, {"wild", "w a I l d"}, {"child", "t S a I l d"}, {"chil|dren", "t S I l|d r\\ @ n"}, {"cra|zy", "k r\\ e I|z i"},
			{"oh", "o U"}, {"ah", "A"}, {"yeah", "j E"}, {"hey", "h e I"}, {"they'll", "D e I l"}, {"learn", "l 3 r\\ n"}, {"earth", "3 r\\ T"},
			{"wear", "w E r\\"}, {"tear", "t E r\\"}, {"bear", "b E r\\"}, {"prayer", "p r\\ E r\\"}, {"comes", "k V m z"}, {"goes", "g o U z"},
			{"ri|ver", "r\\ I|v @ r\\"}, {"sea|son", "s i|z @ n"}, {"rea|son", "r\\ i|z @ n"}, {"si|lence", "s a I|l @ n s"}, {"si|lent", "s a I|l @ n t"},
			{"o|pen", "o U|p @ n"}, {"e|ven", "i|v @ n"}, {"se|ven", "s E|v @ n"}, {"me", "m i"}, {"there's", "D E r\\ z"}};
		constexpr LetterRules::Rule LETTERS[] = {
			{"", "augh", "", "O"}, {"", "aw", "", "O"}, {"", "au", "", "O"}, {"", "air", "", "E r\\"}, {"", "ai", "", "e I"}, {"", "ay", "", "e I"},
			{"", "all", "", "O l"}, {"", "alk", "", "O k"}, {"", "alm", "", "A m"}, {"", "are", "_ s_", "E r\\"}, {"", "arr", "V", "{ r\\"},
			{"w", "ar", "", "O r\\"}, {"", "ar", "", "A r\\"}, {"", "a", "Ce_ Ces_ Ced_ Cen_ Cing_ Cy_ ste_ nge_ ble_ ble_", "e I"}, {"w wh", "a", "", "A"},
			{"", "a", "_", "@"}, {"_", "a", "CV", "@"}, {"V*", "al", "_ s_", "@ l"}, {"V*", "an", "_ s_", "@ n"}, {"V*", "a", "nce_ nt_", "@"}, {"", "a", "", "{"},
			{"m", "b", "_ s_", ""}, {"", "bb", "", "b"}, {"", "b", "", "b"}, {"", "cious", "", "S @ s"}, {"", "cial", "", "S @ l"}, {"", "cc", "E", "k s"},
			{"", "cc", "", "k"}, {"", "ch", "r", "k"}, {"", "ch", "", "t S"}, {"", "ck", "", "k"}, {"s", "c", "E", ""}, {"", "c", "E", "s"}, {"", "c", "", "k"},
			{"", "dge", "_ s_", "d Z"}, {"", "dg", "", "d Z"}, {"", "dd", "", "d"}, {"", "d", "", "d"}, {"", "eigh", "", "e I"}, {"", "ear", "C", "3 r\\"},
			{"", "ear", "", "I r\\"}, {"", "ea", "d_ th lth dy vy", "E"}, {"", "ea", "", "i"}, {"", "eer", "", "I r\\"}, {"", "ee", "", "i"}, {"", "ew", "", "u"},
			{"", "eu", "", "u"}, {"", "ey", "_ s_", "i"}, {"", "ei", "", "i"}, {"", "ere", "_", "I r\\"}, {"", "err", "", "E r\\"}, {"V*", "er", "", "@ r\\"},
			{"", "er", "", "3 r\\"}, {"t d", "ed", "_", "I d"}, {"p k s f x sh ch", "ed", "_", "t"}, {"V*", "ed", "_", "d"}, {"s z x ch sh c g", "es", "_", "I z"},
			{"V*p V*k V*t V*f", "es", "_", "s"}, {"V*", "es", "_", "z"}, {"V*", "e", "_ ly_ ment_ ness_ ful_ less_", ""}, {"", "e", "_", "i"},
			{"", "e", "Ce_", "i"}, {"V*", "en", "_ s_", "@ n"}, {"V*", "el", "_ s_", "@ l"}, {"V*", "e", "nt_ nce_", "@"}, {"", "e", "", "E"}, {"", "ff", "", "f"},
			{"", "f", "", "f"}, {"_", "gn", "", "n"}, {"_", "gh", "", "g"}, {"", "gh", "", ""}, {"", "gg", "", "g"}, {"", "ge", "_", "d Z"}, {"_", "g", "E", "g"},
			{"", "g", "E", "d Z"}, {"", "g", "", "g"}, {"w", "h", "", ""}, {"", "h", "V", "h"}, {"", "h", "", ""}, {"", "igh", "", "a I"},
			{"", "ign", "_ s_", "a I n"}, {"", "ind", "_ s_", "a I n d"}, {"", "ild", "_", "a I l d"}, {"", "ire", "_ s_", "a I r\\"}, {"", "ir", "", "3 r\\"},
			{"V*", "ies", "_", "i z"}, {"V*", "ied", "_", "i d"}, {"", "ie", "_ s_ d_", "a I"}, {"", "ie", "", "i"}, {"", "i", "Ce_ Ces_ Ced_ Cing_ ble_", "a I"},
			{"", "i", "_", "a I"}, {"", "i", "V", "i"}, {"", "i", "", "I"}, {"", "j", "", "d Z"}, {"_", "kn", "", "n"}, {"", "k", "", "k"},
			{"C", "le", "_", "@ l"}, {"C", "les", "_", "@ l z"}, {"", "ll", "", "l"}, {"", "l", "", "l"}, {"", "mm", "", "m"}, {"", "m", "", "m"},
			{"", "ng", "_ C s_ ing_", "N"}, {"", "ng", "E", "n d Z"}, {"", "ng", "", "N g"}, {"", "nk", "", "N k"}, {"", "nn", "", "n"}, {"m", "n", "_", ""},
			{"", "n", "", "n"}, {"", "ough", "t", "O"}, {"", "ough", "", "o U"}, {"", "ould", "", "U d"}, {"", "ook", "", "U k"}, {"", "oor", "", "O r\\"},
			{"", "oo", "", "u"}, {"", "oa", "", "o U"}, {"", "oi", "", "O I"}, {"", "oy", "", "O I"}, {"", "our", "", "a U r\\"}, {"", "ous", "_", "@ s"},
			{"", "ou", "", "a U"}, {"gr thr sh kn fl bl", "own", "_", "o U n"}, {"", "own", "", "a U n"}, {"_n _h _c _w _br _pl", "ow", "_ s_", "a U"},
			{"", "ow", "_ s_ ly_ ing_ n_", "o U"}, {"", "ow", "", "a U"}, {"", "old", "", "o U l d"}, {"", "oll", "_", "o U l"}, {"", "orr", "", "A r\\"},
			{"", "ore", "_ s_", "O r\\"}, {"w", "or", "", "3 r\\"}, {"V*", "or", "_ s_", "@ r\\"}, {"", "or", "", "O r\\"}, {"", "oe", "_ s_", "o U"},
			{"", "o", "Ce_ Ces_ Ced_ Cen_ Cing_ Cy_ ste_ st_", "o U"}, {"", "o", "_", "o U"}, {"V*", "on", "_ s_", "@ n"}, {"", "o", "", "A"}, {"", "ph", "", "f"},
			{"_", "ps", "", "s"}, {"", "pp", "", "p"}, {"", "p", "", "p"}, {"", "qu", "", "k w"}, {"", "q", "", "k"}, {"", "rr", "", "r\\"}, {"", "rh", "", "r\\"},
			{"", "r", "", "r\\"}, {"", "ssion", "", "S @ n"}, {"", "sion", "", "Z @ n"}, {"", "sure", "_", "Z @ r\\"}, {"", "sh", "", "S"}, {"", "sch", "", "s k"},
			{"", "ss", "", "s"}, {"p k t f th gh", "s", "_", "s"}, {"V", "s", "e_ es_ ed_ ing_ V", "z"}, {"V C", "s", "_", "z"}, {"", "s", "", "s"},
			{"", "tch", "", "t S"}, {"", "tion", "", "S @ n"}, {"", "tious", "", "S @ s"}, {"", "tial", "", "S @ l"}, {"", "ture", "_ s_", "t S @ r\\"},
			{"V", "th", "er e_ ing_", "D"}, {"", "th", "", "T"}, {"", "tt", "", "t"}, {"s", "t", "le_ en_", ""}, {"", "t", "", "t"}, {"", "ure", "_", "j U r\\"},
			{"", "ur", "", "3 r\\"}, {"", "ue", "_ s_", "u"}, {"", "ui", "", "u"}, {"g", "u", "V", ""}, {"", "u", "Ce_ Ces_ Ced_ Cing_ Cy_", "u"},
			{"p f b", "u", "ll sh", "U"}, {"_", "u", "nV", "j u"}, {"", "u", "", "V"}, {"", "vv", "", "v"}, {"", "v", "", "v"}, {"_", "wr", "", "r\\"},
			{"", "w", "", "w"}, {"_e", "x", "V", "g z"}, {"_", "x", "", "z"}, {"", "x", "", "k s"}, {"_", "y", "", "j"}, {"_*", "y", "_", "a I"},
			{"", "y", "Ce_", "a I"}, {"", "y", "V", "j"}, {"", "y", "_", "i"}, {"", "y", "", "I"}, {"", "zz", "", "z"}, {"", "z", "", "z"}};

		struct Ending { const char *typed, *soft, *hard; }; // after a voice, after a breath
		constexpr Ending ENDINGS[] = {{"'s", "z", "s"}, {"s", "z", "s"}, {"'ll", "l", "l"}, {"'d", "d", "d"}, {"'ve", "v", "v"}, {"'re", "r\\", "r\\"}};
	}

	// What is known by heart is known with its endings too.
	std::vector<SpeltPiece> EnglishSpelling::word(const std::string &letters)
	{
		static const LetterRules RULES(LETTERS, WORDS);
		if (!RULES.known(letters))
			for (const auto &ending : ENDINGS)
			{
				const std::string typed(ending.typed);
				if (letters.size() <= typed.size() || letters.compare(letters.size() - typed.size(), typed.size(), typed) != 0)
					continue;
				const auto root = letters.substr(0, letters.size() - typed.size());
				if (!RULES.known(root) && typed[0] != '\'')
					continue;
				auto pieces = RULES.read(root);
				const auto last = std::find_if(pieces.rbegin(), pieces.rend(), [](const SpeltPiece &p) { return !p.sounds.empty(); });
				const bool voiced = last == pieces.rend() || SpokenSounds::at(last->sounds.back()).voiced;
				pieces.push_back({static_cast<int>(root.size()), static_cast<int>(typed.size()), LetterRules::soundsOf(voiced ? ending.soft : ending.hard)});
				return pieces;
			}
		return RULES.read(letters);
	}

	void EnglishSpelling::read(std::vector<SpeltWord> &line)
	{
		for (auto &one : line)
			one.pieces = word(one.letters);
	}
}
