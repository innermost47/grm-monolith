// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <juce_graphics/juce_graphics.h>
#include "models/Phrase.hpp"

namespace ui
{
	// A rectangle of the screen seen as a stretch of a phrase: time across, travel or pitch upwards.
	struct PhraseFrame
	{
		juce::Rectangle<float> area;
		double start = 0.0, end = 1.0;
		int lowNote = 36, highNote = 60;

		float x(double time) const { return area.getX() + static_cast<float>((time - start) / (end - start)) * area.getWidth(); }
		double time(float px) const { return start + (end - start) * (px - area.getX()) / area.getWidth(); }
		double quarters(float pixels) const { return pixels * (end - start) / area.getWidth(); }
		float y(float travel) const { return area.getBottom() - travel * area.getHeight(); }
		float travel(float py) const { return std::clamp((area.getBottom() - py) / area.getHeight(), 0.0f, 1.0f); }
		float rowHeight() const { return area.getHeight() / static_cast<float>(highNote - lowNote + 1); }
		int note(float py) const { return lowNote + static_cast<int>((area.getBottom() - py) / rowHeight()); }
		juce::Rectangle<float> bounds(const instrument::PhraseNote &n) const
		{
			const float left = x(n.start), right = x(n.end());
			return {left, area.getBottom() - static_cast<float>(n.note - lowNote + 1) * rowHeight(), right - left, rowHeight()};
		}
		// Shows every note, and at least an octave and a half.
		void fitNotes(const instrument::Phrase::Notes &notes)
		{
			constexpr int SPAN = 18, MARGIN = 2;
			int low = 127, high = 0;
			for (const auto &n : notes)
			{
				low = std::min(low, n.note);
				high = std::max(high, n.note);
			}
			if (notes.empty())
				low = high = instrument::SEQ_DEFAULT_NOTES[0];
			const int missing = std::max(2 * MARGIN, SPAN - (high - low));
			lowNote = std::max(0, low - missing / 2);
			highNote = std::min(127, lowNote + (high - low) + missing);
		}
	};
}
