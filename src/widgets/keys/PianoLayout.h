// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "widgets/keys/KeyScale.h"

// Where the keys of a piano stand across a width. What is drawn over a keyboard takes the same layout as the keys under it.
class PianoLayout
{
public:
	static constexpr int FIRST = 21, LAST = 108;
	static constexpr float LONGEST = 4.5f; // a white key, in its widths: longer, it looks stretched
	explicit PianoLayout(float across = 0.0f) : width(across) {}

	static bool isBlack(int note) { return juce::MidiMessage::isMidiNoteBlack(note); }
	juce::Rectangle<float> key(int note, float height) const
	{
		const float white = whiteWidth(), x = white * static_cast<float>(whitesBefore(note));
		if (isBlack(note))
			return {x - white * 0.31f, 0.0f, white * 0.62f, height * 0.6f};
		return juce::Rectangle<float>(x, 0.0f, white, height).reduced(0.8f, 0.0f);
	}
	// Beside rows that are all as high, one for each semitone, the white keys share those of their group evenly: three of them
	// from C to E, four from F to B. In rows, up from that of the note.
	static juce::Range<float> whiteRows(int note)
	{
		constexpr int SPLIT = 5, OCTAVE = 12; // semitones from C to E
		const int key = note % OCTAVE, low = key < SPLIT ? 0 : SPLIT;
		const float share = key < SPLIT ? 5.0f / 3.0f : 7.0f / 4.0f;
		int before = 0;
		for (int n = low; n < key; ++n)
			before += isBlack(n) ? 0 : 1;
		const float from = static_cast<float>(low - key) + share * static_cast<float>(before);
		return {from, from + share};
	}
	int mostHeight() const { return juce::roundToInt(LONGEST * whiteWidth()); }
	KeyScale scale() const
	{
		std::vector<float> middles;
		for (int note = FIRST; note <= LAST; ++note)
			middles.push_back(key(note, 1.0f).getCentreX());
		return {FIRST, std::move(middles)};
	}
	// The same evenly spread, for what is a curve over the keys: it has no kink, and what stands for a key is still over it.
	KeyScale evenScale() const
	{
		const float step = whiteWidth() * 7.0f / 12.0f;
		auto drift = juce::Range<float>::emptyRange(key(FIRST, 1.0f).getCentreX());
		for (int note = FIRST; note <= LAST; ++note)
			drift = drift.getUnionWith(key(note, 1.0f).getCentreX() - step * static_cast<float>(note - FIRST));
		const float from = drift.getStart() + 0.5f * drift.getLength();
		return KeyScale::even(FIRST, LAST, from, from + step * static_cast<float>(LAST - FIRST));
	}

private:
	float whiteWidth() const { return width / static_cast<float>(whitesBefore(LAST + 1)); }
	static int whitesBefore(int note)
	{
		int count = 0;
		for (int n = FIRST; n < note; ++n)
			count += isBlack(n) ? 0 : 1;
		return count;
	}
	float width;
};
