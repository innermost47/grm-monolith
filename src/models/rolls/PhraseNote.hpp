// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"
#include "models/gestures/GesturePoint.hpp"
#include "models/light/InkPoint.hpp"
#include "models/speech/SungWord.hpp"
#include <vector>

namespace instrument
{
	// A held note of a phrase. Overlapping notes ring together, or slide into each other (Phrase::chords); notes with a gap are attacked again.
	struct PhraseNote
	{
		double start = 0.0, length = 1.0; // quarter notes
		int note = 60;
		float velocity = SEQ_DEFAULT_VELOCITY;
		double drift = 0.0, held = 0.0; // how much later than there it was played, and how much longer (Quantizer)
		bool placed = false;			// a hand put it there: the grid of the phrase leaves it alone
		bool tied = false;				// it goes on from the end of the loop, without a stroke
		double uncutLength = 0.0; // original duration while the loop edge clips this note
		enum class Brush { Plain, Free, Legato, Staccato };
		Brush brush = Brush::Plain;
		std::vector<GesturePoint> contour{}; // fraction of the note, semitones from its key
		// Absolute scale degrees before changing key, including every legato step.
		int degreesPerOctave = 0;
		std::vector<int> degrees{};
		std::vector<InkPoint> ink{}; // immutable source of the stroke, kept on its first note
		int strokeId = 0;
		bool flow = false;
		float contact = static_cast<float>(SEQ_ARTICULATION_INHERIT); // local hardness at this attack
		static constexpr unsigned INTERVALS = (1u << 3) | (1u << 5) | (1u << 6) | (1u << 8);
		unsigned harmony = 0; // requested companion intervals, stored only on the source
		bool companion = false; // derived for playback and display
		double pinA = 0.0, pinB = 0.0; // free section between two fixed fractions of this stroke
		SungWord word; // what it sings, for whoever has a mouth
		bool flexible() const { return pinB > pinA; }
		double betweenPins(double time) const { return ((time - start) / length - pinA) / (pinB - pinA); }
		void forgetDegrees() { degrees.clear(); degreesPerOctave = 0; }
		double span() const { return uncutLength > length ? uncutLength : length; }
		double offset(double time) const;
		void crop(double from, double to);
		double end() const { return start + length; }
		// A hand changes when it sounds: `gridded`, in a phrase that has a grid.
		void settle(bool gridded)
		{
			drift = held = uncutLength = 0.0;
			placed = gridded;
			tied = false;
		}
		bool operator==(const PhraseNote &o) const
		{
			return start == o.start && length == o.length && note == o.note && velocity == o.velocity && drift == o.drift && held == o.held &&
				   placed == o.placed && tied == o.tied && uncutLength == o.uncutLength && brush == o.brush && contour == o.contour &&
				   degreesPerOctave == o.degreesPerOctave && degrees == o.degrees && ink == o.ink && strokeId == o.strokeId && flow == o.flow &&
				   contact == o.contact && harmony == o.harmony && pinA == o.pinA && pinB == o.pinB && word == o.word;
		}
	};
}
