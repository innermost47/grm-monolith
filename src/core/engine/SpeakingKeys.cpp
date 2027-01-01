// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/engine/SpeakingKeys.h"
#include <algorithm>
#include <cmath>
#include <utility>
#include "core/player/speech/People.hpp"

namespace instrument
{
	namespace
	{
		constexpr double PLAIN = 0.5; // the strength of a consonant struck before its vowel
	}

	// An accent is higher as well as louder.
	int SpeakingKeys::heightOf(const Model &model, int module, double velocity)
	{
		const int who = std::clamp(model.modules[module].singer, 0, SINGER_COUNT - 1);
		const int lower = static_cast<int>(std::lround(people::PLAIN_BELOW * 2.0 * (1.0 - std::clamp(velocity, 0.0, 1.0))));
		return people::STRESSED[who] - lower - model.modules[module].keyShift; // the octave of the keyboard moves the melody, not who speaks
	}

	int SpeakingKeys::begin(const Model &model, int module, int key, double velocity, double sampleRate)
	{
		at(module).key = key;
		// Whoever still ends a word begins the next one.
		if (voices.raise(model, module, MouthTable::NONE, key, velocity))
			return NONE;
		return voices.attack(model, key, velocity, sampleRate, 1u << module, KeyboardVoices::Stroke::Direct);
	}

	int SpeakingKeys::obey(const Model &model, int module, const MouthMove &move, double sampleRate)
	{
		auto &mouth = at(module);
		int slot = NONE;
		switch (move.what)
		{
		case MouthMove::What::Say:
		{
			const double velocity = move.velocity > 0.0 ? move.velocity : PLAIN;
			if (mouth.key == NONE)
			{
				mouth.speaks = true;
				slot = begin(model, module, heightOf(model, module, velocity), velocity, sampleRate);
			}
			else if (mouth.speaks && move.velocity > 0.0)
			{
				const int from = std::exchange(mouth.key, heightOf(model, module, velocity));
				voices.raise(model, module, from, mouth.key, velocity);
			}
			voices.say(module, KeyboardVoices::EVERY_KEY, move.words, move.instead ? Utterance::INSTEAD : Utterance::AT_ONCE);
			break;
		}
		case MouthMove::What::Sing:
			if (mouth.key == NONE)
				slot = begin(model, module, move.note, move.velocity, sampleRate);
			else if (mouth.speaks || mouth.alone || model.modules[module].voicing != Voicing::Poly)
			{
				voices.raise(model, module, std::exchange(mouth.key, move.note), move.note, move.velocity);
				mouth.speaks = mouth.alone = false;
				break; // what it says goes on
			}
			else
			{
				mouth.key = move.note;
				slot = voices.attack(model, move.note, move.velocity, sampleRate, 1u << module, KeyboardVoices::Stroke::Direct);
			}
			mouth.speaks = mouth.alone = false;
			voices.say(module, move.note, move.words, Utterance::AT_ONCE);
			break;
		case MouthMove::What::Leave:
		{
			const int back = mouth.note();
			if (model.modules[module].voicing == Voicing::Poly)
				voices.leaveMouth(module, move.note);
			else if (mouth.key == move.note)
				voices.raise(model, module, move.note, back, 0.0);
			if (mouth.key == move.note)
				mouth.key = back;
			break;
		}
		case MouthMove::What::Rest:
			voices.leaveMouth(module, KeyboardVoices::EVERY_KEY);
			mouth.key = NONE;
			mouth.speaks = mouth.alone = false;
			break;
		}
		return slot;
	}

	// As it is heard: where the octave of the keyboard puts it, and as loud as the keys of this module answer.
	void SpeakingKeys::tell(const Model &model, int module, MouthMove move) const
	{
		if (listener == nullptr)
			return;
		const int key = at(module).key;
		if (move.velocity > 0.0)
			move.velocity = model.place(module).strengthOf(move.velocity);
		listener->moved(module, move, key == NONE ? NONE : std::clamp(key + model.modules[module].keyShift, 0, MIDI_KEY_COUNT - 1));
	}

	int SpeakingKeys::press(const Model &model, int module, int key, double velocity, double sampleRate, const VowelSpot *vowel)
	{
		int slot = NONE;
		const bool text = vowel == nullptr && model.modules[module].wordKeys && !model.modules[module].mouthKeys;
		for (const auto &move : text ? read(model, module, key, velocity) : at(module).hand.press(key, velocity, vowel))
		{
			slot = std::max(slot, obey(model, module, move, sampleRate));
			if (!text)
				tell(model, module, move);
		}
		return slot;
	}

	MouthHand::Moves SpeakingKeys::read(const Model &model, int module, int key, double velocity)
	{
		auto &hand = at(module).words;
		const auto &place = model.modules[module];
		const WordHand::Rules rules{place.tiesWords, place.voicing == Voicing::Poly};
		if (texts == nullptr)
			return hand.press(key, velocity, nullptr, rules);
		if (const int wanted = texts->wanted(module); wanted != KeyTexts::NONE)
			hand.go(wanted);
		const auto moves = hand.press(key, velocity, texts->acquire(module), rules);
		texts->release(module);
		texts->tell(module, hand.now(), hand.coming());
		return moves;
	}

	SpeakingKeys::Sung SpeakingKeys::sung(int module, int key) const
	{
		const auto &hand = at(module).words;
		return hand.note() == key ? Sung{hand.now(), hand.tied()} : Sung{};
	}

	void SpeakingKeys::lift(const Model &model, int module, int key)
	{
		auto &mouth = at(module);
		const bool text = mouth.words.holds(key);
		for (const auto &move : text ? mouth.words.lift(key) : mouth.hand.lift(key))
		{
			obey(model, module, move, 0.0);
			if (!text)
				tell(model, module, move);
		}
		if (text && texts != nullptr)
			texts->tell(module, mouth.words.now(), mouth.words.coming());
		mouth.alone = mouth.key != NONE && !mouth.speaks && mouth.note() == NONE;
	}

	void SpeakingKeys::advance(const Model &model, double seconds)
	{
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			auto &mouth = at(m);
			mouth.hand.advance(seconds);
			if (!mouth.words.advance(seconds) || texts == nullptr || !model.modules[m].restsWords)
				continue;
			mouth.words.rest(texts->acquire(m));
			texts->release(m);
			texts->tell(m, WordHand::NONE, mouth.words.coming()); // the page shows where the next key begins
		}
	}

	void SpeakingKeys::follow(const Model &model, unsigned ended)
	{
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			auto &mouth = at(m);
			if (can(model, m) && (ended >> m & 1u) == 0)
				continue;
			if (mouth.key != NONE)
				voices.leaveMouth(m, KeyboardVoices::EVERY_KEY);
			auto words = mouth.words;
			words.drop();
			mouth = {};
			mouth.words = words;
		}
	}
}
