// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <optional>
#include "core/PhraseRecorder.h"
#include "models/Phrase.hpp"

namespace instrument
{
	// Turns what the recorder saw into notes and curves, as it comes. A moved knob replaces its curve from the
	// moment it is touched until it is left alone; every other curve stays. A controller's steps become slopes.
	class PhraseTake
	{
	public:
		// Applies everything new. Returns whether the phrase changed.
		bool drain(PhraseRecorder &recorder, Phrase &phrase);
		// Closes the gestures in progress.
		void finish(Phrase &phrase);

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
		};
		void knob(const PhraseTouch &touch, Phrase &phrase);
		void key(const PhraseTouch &touch, Phrase &phrase);
		void close(int target, Phrase &phrase);
		void release(int note, double position, double song, Phrase &phrase);
		std::array<Stroke, LfoRateBase> strokes;
		std::array<std::optional<Key>, 128> keys;
		Phrase::Notes played;
		double lastPosition = 0.0, lastSong = 0.0;
	};
}
