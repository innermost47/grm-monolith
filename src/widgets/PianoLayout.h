// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "KeyScale.h"

// Where the keys of a piano stand across a width. What is drawn over a keyboard takes the same layout as the keys under it.
class PianoLayout
{
public:
	static constexpr int FIRST = 21, LAST = 108;
	explicit PianoLayout(float across = 0.0f) : width(across) {}

	static bool isBlack(int note) { return juce::MidiMessage::isMidiNoteBlack(note); }
	juce::Rectangle<float> key(int note, float height) const
	{
		const float white = width / static_cast<float>(whitesBefore(LAST + 1)), x = white * static_cast<float>(whitesBefore(note));
		if (isBlack(note))
			return {x - white * 0.31f, 0.0f, white * 0.62f, height * 0.6f};
		return juce::Rectangle<float>(x, 0.0f, white, height).reduced(0.8f, 0.0f);
	}
	KeyScale scale() const
	{
		std::vector<float> middles;
		for (int note = FIRST; note <= LAST; ++note)
			middles.push_back(key(note, 1.0f).getCentreX());
		return {FIRST, std::move(middles)};
	}

private:
	static int whitesBefore(int note)
	{
		int count = 0;
		for (int n = FIRST; n < note; ++n)
			count += isBlack(n) ? 0 : 1;
		return count;
	}
	float width;
};
