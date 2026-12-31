// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <optional>
#include <vector>
#include "models/rolls/PhraseTouch.hpp"
#include "models/rolls/Phrase.hpp"
#include "models/dice/TakeRules.hpp"

namespace instrument
{
	// Turns what the recorder saw into notes and curves, as it comes. A moved knob replaces its curve from the
	// moment it is touched until it is left alone; every other curve stays. A controller's steps become slopes.
	class PhraseTake
	{
	public:
		static void erase(Phrase &phrase, double from, double to);
		void obey(const TakeRules &wanted) { rules = wanted; }
		bool holds(int note) const { return keys[static_cast<std::size_t>(note & 127)].has_value(); }
		void add(const PhraseTouch &touch, Phrase &phrase, const SungWord &word = {}); // to be arranged once all are added; word: that a key sang
		// On a grid a note may go further than the hand: it is written once the playhead, now at `position`, is beyond it,
		// not to be heard twice.
		bool waits() const { return !waiting.empty(); }
		bool follow(double position, Phrase &phrase); // whether it wrote something
		// Closes the gestures in progress.
		void finish(Phrase &phrase, double beat = -1.0);

	private:
		struct Stroke
		{
			Phrase::Curve points;
			double song = 0.0;
		};
		struct Key
		{
			double position = 0.0, song = 0.0;
			float velocity = 0.0f;
			PaintBrush paint{};
			SungWord word;
		};
		struct Waiting
		{
			int note = 0;
			double position = 0.0, length = 0.0; // as it was played, across the end of the loop if it was held there
			float velocity = 0.0f;
			double released = 0.0; // the playhead then
			double song = 0.0;	   // when it was struck
			PaintBrush paint{};
			SungWord word;
		};
		void knob(const PhraseTouch &touch, Phrase &phrase);
		void key(const PhraseTouch &touch, Phrase &phrase, const SungWord &word);
		void close(int target, Phrase &phrase);
		void release(int note, double position, double song, Phrase &phrase);
		struct Played
		{
			PhraseNote note;
			double song = 0.0;
		};
		void begin(const PhraseTouch &touch, Phrase &phrase);
		static double paintEnd(const Waiting &stroke);
		void paint(const Waiting &stroke, Phrase &phrase);
		void write(const Waiting &stroke, Phrase &phrase);
		std::array<Stroke, PHRASE_LANES> strokes;
		std::array<std::optional<Key>, 128> keys;
		std::vector<Played> played;
		TakeRules rules;
		std::vector<Waiting> waiting;
		double lastPosition = 0.0, lastSong = 0.0;
	};
}
