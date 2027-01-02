// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/winds/voice/SpellingTest.h"
#include <cstdio>
#include <memory>
#include <string>
#include "core/player/speech/SpokenSounds.h"
#include "core/player/speech/WordReader.h"
#include "core/rolls/sung/SongText.h"
#include "models/sequencer/SequencerData.h"

namespace grmtest
{
	using namespace instrument;
	namespace
	{
		constexpr double BAR = 4.0;
		struct Case { const char *typed, *heard; };
		constexpr Case FRENCH[] = {
			{"sur le car-reau de la fe-n\xc3\xaa" "tre", "sy\xca\x81 l\xc9\x99 ka-\xca\x81o d\xc9\x99 la f\xc9\x99-n\xc9\x9bt\xca\x81"},
			{"s'a-gi-tent de pe-tits \xc3\xaa" "tres", "sa-\xca\x92i-t\xc9\x99 d\xc9\x99 p\xc9\x99-ti z\xc9\x9bt\xca\x81"},
			{"s'agitent", "sa-\xca\x92it"},
			{"ils tournent ils dansent", "il tu\xca\x81n il d\xc9\x91\xcc\x83s"},
			{"tous en ca-dence", "tu z\xc9\x91\xcc\x83 ka-d\xc9\x91\xcc\x83s"},
			{"petits, amis", "p\xc9\x99-ti a-mi"},
			{"petits h\xc3\xa9ros", "p\xc9\x99-ti e-\xca\x81o"},
			{"dio di-o", "djo di-o"},
			{"lu-i lou-er", "ly-i lu-e"},
			{"lait rue", "l\xc9\x9b \xca\x81y"},
			{"comme une lune", "k\xc9\x94m yn lyn"},
			{"comment \xc3\xa7" "a manque", "k\xc9\x94-m\xc9\x91\xcc\x83 sa m\xc9\x91\xcc\x83k"},
			{"com-ment u-ne lu-ne", "k\xc9\x94-m\xc9\x91\xcc\x83 y-n\xc9\x99 ly-n\xc9\x99"},
			{"puissance qui viendrait du ventre", "p\xc9\xa5i-s\xc9\x91\xcc\x83s ki vj\xc9\x9b\xcc\x83-d\xca\x81\xc9\x9b dy v\xc9\x91\xcc\x83t\xca\x81"},
			{"ils parlent, elles chantent", "il pa\xca\x81l \xc9\x9bl \xca\x83\xc9\x91\xcc\x83t"},
			{"les enfants des amis", "le z\xc9\x91\xcc\x83-f\xc9\x91\xcc\x83 de za-mi"},
			{"les h\xc3\xa9ros et les yeux", "le e-\xca\x81o e le zj\xc3\xb8"},
			{"deux oiseaux, des huiles", "d\xc3\xb8 zwa-zo de z\xc9\xa5il"},
			{"les huit whiskys", "le \xc9\xa5it wis-ki"},
			{"un homme est venu", "\xc5\x93\xcc\x83 n\xc9\x94m \xc9\x9b v\xc9\x99-ny"},
			{"la fille travaille bien", "la fij t\xca\x81" "a-vaj bj\xc9\x9b\xcc\x83"},
			{"ville tranquille", "vil t\xca\x81\xc9\x91\xcc\x83-kil"},
			{"j'ai mang\xc3\xa9 l'orange", "\xca\x92" "e m\xc9\x91\xcc\x83-\xca\x92" "e l\xc9\x94-\xca\x81\xc9\x91\xcc\x83\xca\x92"},
			{"quelque chose de na\xc3\xaf" "f", "k\xc9\x9blk \xca\x83oz d\xc9\x99 na-if"},
			{"question d'attention", "k\xc9\x9bs-tj\xc9\x94\xcc\x83 da-t\xc9\x91\xcc\x83-sj\xc9\x94\xcc\x83"},
			{"gloire au c\xc5\x93ur", "\xc9\xa1lwa\xca\x81 o k\xc5\x93\xca\x81"},
			{"aujourd'hui", "o-\xca\x92u\xca\x81-d\xc9\xa5i"}};
		constexpr Case ENGLISH[] = {
			{"walking down the street", "w\xc9\x94k-\xc9\xaa\xc5\x8b da\xca\x8an \xc3\xb0\xc9\x99 st\xc9\xb9it"},
			{"little table", "l\xc9\xaa-t\xc9\x99l te\xc9\xaa-b\xc9\x99l"},
			{"love me tender", "l\xca\x8cv mi t\xc9\x9bn-d\xc9\x99\xc9\xb9"},
			{"you don't know", "ju do\xca\x8ant no\xca\x8a"},
			{"the light makes songs", "\xc3\xb0\xc9\x99 la\xc9\xaat me\xc9\xaaks s\xc9\x91\xc5\x8bz"},
			{"beautiful world", "bju-t\xc9\xaa-f\xc9\x99l w\xc9\x9c\xc9\xb9ld"},
			{"through the night", "\xce\xb8\xc9\xb9u \xc3\xb0\xc9\x99 na\xc9\xaat"},
			{"friends' hearts", "f\xc9\xb9\xc9\x9bndz h\xc9\x91\xc9\xb9ts"},
			{"something broken", "s\xca\x8cm-\xce\xb8\xc9\xaa\xc5\x8b b\xc9\xb9o\xca\x8a-k\xc9\x99n"},
			{"people dance", "pi-p\xc9\x99l d\xc3\xa6ns"},
			{"we'll be singing", "wil bi s\xc9\xaa-\xc5\x8b\xc9\xaa\xc5\x8b"}};

		bool check(bool condition, const std::string &what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what.c_str());
			return condition;
		}
		juce::String text(const char *utf8) { return juce::String::fromUTF8(utf8); }

		std::string heard(const juce::String &typed, Spelling spelling)
		{
			std::string all;
			for (const auto &word : WordReader::line(typed, spelling))
				all += WordReader::spell(word.sounds).toStdString() + (word.joins ? "-" : " ");
			return all.substr(0, all.empty() ? 0 : all.size() - 1);
		}

		template <std::size_t N>
		bool reads(const Case (&cases)[N], Spelling spelling)
		{
			bool ok = true;
			for (const auto &[typed, wanted] : cases)
			{
				if (const auto found = heard(text(typed), spelling); found != wanted)
					ok = check(false, std::string(typed) + " is said " + found + ", not " + wanted);
				// What is shown is typed again as it stands: it says the same.
				const auto shown = WordReader::text(WordReader::line(text(typed), spelling));
				if (heard(shown, spelling) != wanted)
					ok = check(false, shown.toStdString() + ", as it is shown, is said " + heard(shown, spelling));
			}
			return ok & check(ok, std::to_string(N) + " lines are said as " + SPELLING_NAMES[static_cast<int>(spelling)]);
		}

		Phrase song(const char *words)
		{
			Phrase phrase;
			phrase.enabled = phrase.voice = true;
			phrase.length = phrase.loopEnd = BAR;
			for (int i = 0; i < 4; ++i)
				phrase.notes.push_back({static_cast<double>(i), 1.0, 60, 0.8f});
			phrase.arrange();
			SongText::setPage(phrase, BAR, {text(words)});
			return phrase;
		}

		bool rewritten()
		{
			auto phrase = song("la lune parle");
			bool ok = check(SongText(phrase, BAR).text(0) == "la lu-ne par-le" && phrase.waiting.size() == 1, "letter by letter, each e has its note");
			auto before = phrase;
			SongText::spell(phrase, BAR, Spelling::French);
			ok &= check(SongText(phrase, BAR).text(0) == "la lune parle" && phrase.waiting.empty(), "as French, a silent e has none: " + SongText(phrase, BAR).text(0).toStdString());
			SongText::spell(phrase, BAR, Spelling::Letters);
			ok &= check(SongText(phrase, BAR).text(0) == "la lu-ne par-le", "and back");

			// A sound set by hand stays, under another spelling and when another word is typed.
			before.notes[0].word.sounds.vowels[0].which = static_cast<std::int8_t>(SpokenSounds::find("o"));
			before.notes[0].word.chosen = true;
			SongText::spell(before, BAR, Spelling::French);
			const auto own = before.notes[0].word.sounds;
			SongText::setPage(before, BAR, {"la lune chante"});
			ok &= check(WordReader::spell(own) == "lo" && before.notes[0].word.sounds == own && WordReader::spell(before.notes[2].word.sounds) == text("\xca\x83\xc9\x91\xcc\x83t"), "a sound set by hand stays, the new word is French");

			// What a word says follows the words that come before it.
			auto many = song("");
			many.spelling = Spelling::French;
			SongText::setPage(many, BAR, {"chats parlent"});
			SongText::setPage(many, BAR, {"ils parlent"});
			ok &= check(WordReader::spell(many.notes[1].word.sounds) == text("pa\xca\x81l"), "a word is read again when its neighbours change");

			auto data = std::make_unique<SequencerData>(), again = std::make_unique<SequencerData>();
			data->phrases.set({0, 0}, many);
			again->fromXml(*data->toXml());
			const auto kept = again->phrases.get({0, 0});
			return ok & check(kept != nullptr && kept->spelling == Spelling::French && kept->notes[1].word.sounds == many.notes[1].word.sounds, "the spelling is kept with the project");
		}

		// Whatever is typed is read without a fall, and comes back.
		bool anything()
		{
			bool ok = true;
			for (const auto spelling : {Spelling::French, Spelling::English})
				for (const char *typed : {"", "-", "--", "'", "l'", "x", "_ _", "aaaa", "-a-", "a--b", "123", "\xe2\x99\xa5", "\xd0\xb4\xd0\xb0", "qu'", "brrr!", "e-e-e", "'s", "wa- _ ter", "\xc5\x93uf"})
					for (const auto &word : WordReader::line(text(typed), spelling))
						ok &= word.text.size() <= text(typed).getNumBytesAsUTF8();
			const char *held = "wa- _ ter";
			return check(ok && WordReader::text(WordReader::line(held, Spelling::English)) == held, "anything can be typed, and a held vowel stays where it is");
		}
	}

	bool SpellingTest::run() { return reads(FRENCH, Spelling::French) & reads(ENGLISH, Spelling::English) & rewritten() & anything(); }
}
