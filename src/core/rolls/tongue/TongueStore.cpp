// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/rolls/tongue/TongueStore.h"
#include <algorithm>
#include <iterator>
#include "core/player/speech/SpokenSounds.h"
#include "core/player/speech/SyllableSigns.h"
#include "core/rolls/tongue/TongueMaker.h"
#include "models/speech/SungWord.hpp"

namespace instrument
{
	namespace
	{
		constexpr const char *SCHEMES[] = {"AABB", "ABAB", "AABA"};
		constexpr const char *PLACES[] = {"first", "second", "third last", "before last", "last", "anywhere"};
		constexpr std::size_t MOST_WORDS = 256, MOST_SOUNDS = 64, MOST_SYLLABLES = 8;

		juce::String signs(const Tongue::Sounds &sounds)
		{
			juce::StringArray all;
			for (const auto sound : sounds)
				all.add(juce::String::fromUTF8(SpokenSounds::at(sound).symbol));
			return all.joinIntoString(" ");
		}
		juce::String signs(const std::vector<Tongue::Sounds> &groups)
		{
			juce::StringArray all;
			for (const auto &one : groups)
				all.add(signs(one));
			return all.joinIntoString(",");
		}
		std::vector<Tongue::Sounds> groupsOf(const juce::String &text)
		{
			std::vector<Tongue::Sounds> all;
			for (const auto &one : juce::StringArray::fromTokens(text, ",", ""))
				if (auto sounds = TongueMaker::soundsOf(one.toRawUTF8()); !sounds.empty() && all.size() < MOST_SOUNDS && sounds.size() <= static_cast<std::size_t>(Syllable::MOST))
					all.push_back(std::move(sounds));
			return all;
		}
		Tongue::Sounds only(const juce::String &text, bool vowels)
		{
			auto sounds = TongueMaker::soundsOf(text.toRawUTF8());
			sounds.erase(std::remove_if(sounds.begin(), sounds.end(), [vowels](std::int8_t s) { return SpokenSounds::at(s).vowel != vowels; }), sounds.end());
			return sounds;
		}
		void writeWords(juce::XmlElement &xml, const char *tag, const std::vector<Tongue::Word> &words)
		{
			for (const auto &word : words)
			{
				juce::StringArray said;
				for (const auto &one : word.said)
					said.add(SyllableSigns::write(one));
				auto *own = xml.createNewChildElement(tag);
				own->setAttribute("says", said.joinIntoString("/"));
				if (!word.small())
					own->setAttribute("struck", word.struck);
			}
		}
		std::vector<Tongue::Word> readWords(const juce::XmlElement &xml, const char *tag, bool small)
		{
			std::vector<Tongue::Word> words;
			for (const auto *own : xml.getChildWithTagNameIterator(tag))
			{
				Tongue::Word word;
				for (const auto &one : juce::StringArray::fromTokens(own->getStringAttribute("says"), "/", ""))
					if (auto said = SyllableSigns::read(one); said.vowels[0].which >= 0 && word.said.size() < MOST_SYLLABLES)
						word.said.push_back(std::move(said));
				if (word.said.empty() || words.size() >= MOST_WORDS || (small && word.said.size() != 1))
					continue;
				if (!small)
					word.struck = juce::jlimit(0, static_cast<int>(word.said.size()) - 1, own->getIntAttribute("struck"));
				words.push_back(std::move(word));
			}
			return words;
		}
		int indexOf(const char *const *names, int count, const juce::String &name, int otherwise)
		{
			for (int i = 0; i < count; ++i)
				if (name == names[i])
					return i;
			return otherwise;
		}
	}

	void TongueStore::write(juce::XmlElement &phrase, const SongDice &dice)
	{
		if (dice == SongDice{})
			return;
		auto &xml = *phrase.createNewChildElement("DICE");
		xml.setAttribute("rhymes", SCHEMES[static_cast<int>(dice.scheme)]);
		if (dice.renews)
			xml.setAttribute("renews", true);
		if (dice.bols)
			xml.setAttribute("bols", true);
		juce::StringArray kept;
		for (const int line : dice.kept)
			kept.add(juce::String(line));
		if (!kept.isEmpty())
			xml.setAttribute("kept", kept.joinIntoString(" "));
		if (dice.tongue == nullptr)
			return;
		const auto &tongue = *dice.tongue;
		auto &own = *xml.createNewChildElement("TONGUE");
		own.setAttribute("vowels", signs(tongue.vowels));
		own.setAttribute("onsets", signs(tongue.onsets));
		own.setAttribute("groups", signs(tongue.groups));
		own.setAttribute("ends", signs(tongue.ends));
		own.setAttribute("closed", tongue.closed);
		own.setAttribute("struck", PLACES[static_cast<int>(tongue.struck)]);
		own.setAttribute("agrees", tongue.agrees);
		writeWords(own, "SAYS", tongue.words);
		writeWords(own, "SMALL", tongue.small);
	}

	SongDice TongueStore::read(const juce::XmlElement &phrase)
	{
		SongDice dice;
		const auto *xml = phrase.getChildByName("DICE");
		if (xml == nullptr)
			return dice;
		dice.scheme = static_cast<RhymeScheme>(indexOf(SCHEMES, static_cast<int>(std::size(SCHEMES)), xml->getStringAttribute("rhymes"), 0));
		dice.renews = xml->getBoolAttribute("renews");
		dice.bols = xml->getBoolAttribute("bols");
		for (const auto &line : juce::StringArray::fromTokens(xml->getStringAttribute("kept"), " ", ""))
			if (line.isNotEmpty())
				dice.kept.insert(juce::jlimit(0, SungWord::MOST_LINES - 1, line.getIntValue()));
		const auto *own = xml->getChildByName("TONGUE");
		if (own == nullptr)
			return dice;
		Tongue tongue;
		tongue.vowels = only(own->getStringAttribute("vowels"), true);
		tongue.onsets = groupsOf(own->getStringAttribute("onsets"));
		tongue.groups = groupsOf(own->getStringAttribute("groups"));
		tongue.ends = only(own->getStringAttribute("ends"), false);
		tongue.closed = juce::jlimit(0.0, 1.0, own->getDoubleAttribute("closed"));
		tongue.struck = static_cast<Tongue::Struck>(indexOf(PLACES, static_cast<int>(std::size(PLACES)), own->getStringAttribute("struck"), static_cast<int>(Tongue::Struck::BeforeLast)));
		tongue.agrees = own->getBoolAttribute("agrees");
		tongue.words = readWords(*own, "SAYS", false);
		tongue.small = readWords(*own, "SMALL", true);
		if (!tongue.vowels.empty() && !tongue.onsets.empty() && !tongue.words.empty() && !tongue.small.empty()) // the dice need all of it
			dice.tongue = std::make_shared<const Tongue>(std::move(tongue));
		return dice;
	}
}
