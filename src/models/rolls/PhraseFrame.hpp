// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <cmath>
#include <juce_graphics/juce_graphics.h>
#include "models/rolls/Phrase.hpp"

namespace ui
{
	// A rectangle of the screen seen as a stretch of a phrase: time across, travel or pitch upwards.
	struct PhraseFrame
	{
		juce::Rectangle<float> area;
		double start = 0.0, end = 1.0;	// quarter notes
		double low = 36.0, high = 61.0; // semitones at the lower and the upper edge: the row of a note goes up to the next one
		int foldFrom = 0, foldSpan = 0; // notes stand on the rows of one stretch of `foldSpan` semitones from there on. 0: where they sound

		bool folds() const { return foldSpan > 0; }
		int shown(int note) const { return folds() ? foldFrom + ((note - foldFrom) % foldSpan + foldSpan) % foldSpan : note; } // its row

		float x(double time) const { return area.getX() + static_cast<float>((time - start) / (end - start)) * area.getWidth(); }
		double time(float px) const { return start + (end - start) * (px - area.getX()) / area.getWidth(); }
		double quarters(float pixels) const { return pixels * (end - start) / area.getWidth(); }
		float y(float travel) const { return area.getBottom() - travel * area.getHeight(); }
		float travel(float py) const { return std::clamp((area.getBottom() - py) / area.getHeight(), 0.0f, 1.0f); }
		double rows() const { return high - low; }
		float rowHeight() const { return area.getHeight() / static_cast<float>(rows()); }
		double pitch(float py) const { return low + (area.getBottom() - py) / rowHeight(); }
		int note(float py) const { return static_cast<int>(std::floor(pitch(py))); }
		int lowest() const { return static_cast<int>(std::floor(low)); } // of the rows in sight, even cut by an edge
		int highest() const { return static_cast<int>(std::ceil(high)) - 1; }
		juce::Rectangle<float> row(int note) const { return {area.getX(), area.getBottom() - static_cast<float>(note + 1 - low) * rowHeight(), area.getWidth(), rowHeight()}; }
		juce::Rectangle<float> bounds(const instrument::PhraseNote &n) const { return row(shown(n.note)).withLeft(x(n.start)).withRight(x(n.end())); }
		// Shows every note, and at least `span` semitones.
		void fitNotes(const instrument::Phrase::Notes &notes, int span = 18)
		{
			constexpr int MARGIN = 2;
			int lowNote = 127, highNote = 0;
			for (const auto &n : notes)
			{
				lowNote = std::min(lowNote, n.note);
				highNote = std::max(highNote, n.note);
				for (const auto &point : n.contour)
				{
					lowNote = std::min(lowNote, n.note + static_cast<int>(std::floor(point.value)));
					highNote = std::max(highNote, n.note + static_cast<int>(std::ceil(point.value)));
				}
			}
			if (notes.empty())
				lowNote = highNote = instrument::SEQ_DEFAULT_NOTES[0];
			const int across = highNote - lowNote, missing = std::max(2 * MARGIN, span - across);
			low = std::max(0, lowNote - missing / 2);
			high = std::min(128.0, low + across + missing + 1);
		}
	};
}
