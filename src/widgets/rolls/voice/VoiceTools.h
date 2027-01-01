// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include "widgets/rolls/voice/SungKeysButton.h"
#include "widgets/shell/UiContext.h"

// Over the notes of a voice roll: what a hand draws on them, the words, the mouth beside them, and whether the keys sing those words.
class VoiceTools final : public juce::Component
{
public:
	enum class Brush { None, Line, Vibrato };
	explicit VoiceTools(UiContext &context);

	void refresh(bool voice, bool locked, int track);
	Brush brush() const;
	static int width();
	std::function<void()> onWrite, onMouth;

	void resized() override;

private:
	void choose(juce::TextButton &wanted);
	UiContext &ui;
	juce::TextButton line{"Line"}, vibrato{"Vibrato"}, words{"Write the words"}, mouth{"Mouth, words"};
	SungKeysButton keys;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VoiceTools)
};
