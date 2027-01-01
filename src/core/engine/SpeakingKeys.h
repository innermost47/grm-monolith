// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/engine/KeyboardVoices.h"
#include "core/player/speech/MouthHand.h"
#include "core/player/speech/MouthListener.h"
#include "core/player/speech/WordHand.h"
#include "core/rolls/sung/KeyTexts.h"
#include "core/winds/SungBreath.h"

namespace instrument
{
	// The modules whose keys are a mouth: what their fingers ask, told to the voices that sound. One mouth speaks, at the height of whoever it
	// is; notes held over it make it sing, and each note more is one more mouth that says the same. Or they sing a text, a key, a syllable. Audio
	// thread.
	class SpeakingKeys
	{
	public:
		explicit SpeakingKeys(KeyboardVoices &played) : voices(played) {}
		static bool are(const Model &model, int module) { return model.modules[module].mouthKeys || model.modules[module].wordKeys; }
		void sing(KeyTexts *written) { texts = written; } // before anything sounds
		void tellTo(MouthListener *who) { listener = who; } // what the keys of a mouth make it do; before anything sounds
		static bool can(const Model &model, int module) { return SungBreath::speaks(model.modules[module]); } // the window has a mouth of its own
		// A new slot, or -1: as KeyboardVoices::attack.
		int press(const Model &model, int module, int key, double velocity, double sampleRate, const VowelSpot *vowel = nullptr);
		void lift(const Model &model, int module, int key);
		bool holds(int module, int key) const { return at(module).hand.holds(key) || at(module).words.holds(key); }
		// What the last key sang: a syllable of the text of its module, or NONE; `tied`: only its vowel.
		struct Sung
		{
			int syllable = NONE;
			bool tied = false;
		};
		Sung sung(int module, int key) const;
		void advance(const Model &model, double seconds); // now and then
		void follow(const Model &model, unsigned ended); // of the modules whose keys are no longer that
		void forget() { mouths = {}; } // whatever sounded is gone already

	private:
		static constexpr int NONE = -1;
		struct Mouth
		{
			MouthHand hand;
			WordHand words;
			int note() const { return words.note() != WordHand::NONE ? words.note() : hand.note(); } // the last one held
			int key = NONE;		 // the one its voice is on
			bool speaks = false; // at a height nobody asked
			bool alone = false;	 // the note is left, the mouth still open on it
		};
		Mouth &at(int module) { return mouths[static_cast<std::size_t>(module)]; }
		const Mouth &at(int module) const { return mouths[static_cast<std::size_t>(module)]; }
		static int heightOf(const Model &model, int module, double velocity);
		int obey(const Model &model, int module, const MouthMove &move, double sampleRate);
		void tell(const Model &model, int module, MouthMove move) const;
		MouthHand::Moves read(const Model &model, int module, int key, double velocity);
		int begin(const Model &model, int module, int key, double velocity, double sampleRate);

		KeyboardVoices &voices;
		KeyTexts *texts = nullptr;
		MouthListener *listener = nullptr;
		std::array<Mouth, NUM_MODULES> mouths{};
	};
}
