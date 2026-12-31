// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include "models/speech/SungWord.hpp"
#include "widgets/knobs/ValueKnob.h"
#include "widgets/speech/ConsonantTable.h"
#include "widgets/speech/MouthView.h"
#include "widgets/speech/SoundChips.h"
#include "widgets/speech/VowelBoard.h"

// Beside the notes of a voice roll: the mouth that sings, and the sounds of the syllable that is chosen, to change them one by one. While it plays, it
// follows the singer unless Follow is off.
class SingerPanel final : public juce::Component
{
public:
	using Part = SoundChips::Part;
	using Place = SoundChips::Place;
	explicit SingerPanel(UiContext &context);

	void setModule(int module);
	// The syllable a hand works on, nullptr when none is chosen; `tied`: it goes on with the vowel before.
	void choose(const instrument::SungWord *word, bool locked);
	void choosePlace(Place place);
	Place place() const { return chosen; }
	void advance(double elapsedSeconds, bool playing, const instrument::SungWord *sung); // sung: under the playhead
	bool follows() const { return live; }

	std::function<void(const instrument::SungWord &word, bool done)> onChange;

	void paint(juce::Graphics &g) override;
	void resized() override;

	static constexpr int WIDTH = 296, LEAST_HEIGHT = 230; // px

private:
	const instrument::SungWord *shown() const { return live ? (sung ? &*sung : nullptr) : own ? &*own : nullptr; }
	void refresh();
	void setSound(int sound);
	void setVowel(instrument::VowelSpot at, bool done);
	void change(const std::function<void(instrument::SungWord &)> &how, bool done = true);
	void remove();
	instrument::Syllable::Sound *sound(instrument::SungWord &word) const; // the one that is chosen, or nullptr

	UiContext &ui;
	int module = -1;
	juce::TextButton follow{"Follow"}, cords{"The cords beat"}, puffed{"Puffed"}, drawn{"Long"}, nose{"Nose"}, less{"Remove"};
	ValueKnob stress;
	std::unique_ptr<MouthView> mouth;
	std::unique_ptr<SoundChips> chips;
	std::unique_ptr<ConsonantTable> consonants;
	std::unique_ptr<VowelBoard> vowels;
	std::optional<instrument::SungWord> own, sung;
	Place chosen;
	bool live = false, locked = false, pulling = false;
	juce::Rectangle<int> word, tables;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SingerPanel)
};
