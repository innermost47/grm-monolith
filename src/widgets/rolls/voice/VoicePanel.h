// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/rolls/voice/SingerPanel.h"
#include "widgets/rolls/voice/SongPage.h"

// Beside the notes of a voice roll, two pages: the mouth that sings, and the words it says.
class VoicePanel final : public juce::Component
{
public:
	VoicePanel(UiContext &context, PhraseSheet &sheet);

	SingerPanel &mouth() { return singer; }
	SongPage &words() { return song; }
	void setModule(int module);
	void advance(double elapsedSeconds, bool playing, const instrument::SungWord *sung); // sung: under the playhead

	void paint(juce::Graphics &g) override;
	void resized() override;

	static constexpr int WIDTH = SingerPanel::WIDTH, LEAST_HEIGHT = 230; // px

private:
	void turn(bool toWords);
	UiContext &ui;
	juce::TextButton faces{"Mouth"}, page{"Words"}, follow{"Follow"};
	SingerPanel singer;
	SongPage song;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VoicePanel)
};
