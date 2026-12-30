// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>

class PhraseCurve;
class PhraseSheet;
class TrackKnobs;

// The same set of movements in the full editor and under the notes of a track.
class CurveShapes final : public juce::TextButton
{
public:
	CurveShapes(PhraseSheet &sheet, const TrackKnobs &knobs, PhraseCurve &curve);
	juce::PopupMenu menu();

private:
	PhraseSheet &sheet;
	const TrackKnobs &knobs;
	PhraseCurve &curve;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CurveShapes)
};
