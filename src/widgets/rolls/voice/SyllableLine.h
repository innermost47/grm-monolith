// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <optional>
#include <vector>
#include "models/speech/SungSound.hpp"
#include "widgets/rolls/phrase/PhraseBoard.h"

// Under the notes of a voice roll: the words as they are read, and every sound of them where it is heard. A click chooses one, and its right edge makes
// a consonant twice as long.
class SyllableLine final : public PhraseBoard
{
public:
	explicit SyllableLine(PhraseSheet &sheet);

	void follow() override;
	void light(std::optional<instrument::SungSound> chosen); // what a hand works on
	const std::vector<instrument::SungSound> &sounds() const { return all; }
	juce::Rectangle<float> boundsOf(const instrument::SungSound &sound) const;
	std::function<void(const instrument::SungSound &sound)> onChoose;
	std::function<void(const instrument::SungSound &sound, bool drawn)> onStretch;

	void act(instrument::ClipAct) override {}
	bool displaysLock() const override { return sheet.isLocked(instrument::NOTE_LANE); }
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseDrag(const juce::MouseEvent &e) override;
	void mouseUp(const juce::MouseEvent &e) override;
	void mouseMove(const juce::MouseEvent &e) override;

private:
	void paintBoard(juce::Graphics &g) override;
	juce::String describe(juce::Point<float> position) const override;
	const instrument::SungSound *soundAt(juce::Point<float> position) const;
	bool isDrawn(const instrument::SungSound &sound) const;
	bool onEdge(const instrument::SungSound &sound, juce::Point<float> position) const;

	std::vector<instrument::SungSound> all;
	instrument::PhraseBank::Shared told; // the phrase they come from
	double tempo = 0.0;
	std::optional<instrument::SungSound> chosen, pulled;
	bool panning = false;
};
