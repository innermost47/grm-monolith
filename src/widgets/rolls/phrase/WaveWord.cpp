// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/rolls/phrase/WaveWord.h"
#include "core/feel/AttackField.h"

juce::String WaveWord::of(const PhraseSheet &sheet, bool rested)
{
	const auto &data = sheet.data();
	if (sheet.isLocked(instrument::NOTE_LANE))
		return "Its notes are locked";
	if (!sheet.getVoice().pitched)
		return "A drum has no pitch to bend";
	if (!sheet.getVoice().sequenced)
		return "Its Sequencer switch is off";
	if (!data.isAudible(sheet.getTrack()))
		return "Its track is silent";
	if (!data.isPlaying.load())
		return "Moves with Play";
	if (sheet.playhead() < 0.0)
		return "This page is not playing";
	return rested ? "Waits for a stroke" : "";
}
