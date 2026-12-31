// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <memory>
#include "widgets/bodies/BreathColumn.h"
#include "widgets/shell/IconButton.h"

// In front of the air of a phrase: how its player breathes, and what writes the breaths that are missing.
class PhraseAirHead final : public juce::Component
{
public:
	explicit PhraseAirHead(UiContext &context);

	void show(int track, bool folded, bool locked, bool foreseen); // `foreseen`: the line knows where the air ends
	bool isFolded() const { return folded; }
	std::function<void()> onFold, onFind;
	std::function<void(bool on)> onLock;

	void paint(juce::Graphics &g) override;
	void resized() override;
	void mouseUp(const juce::MouseEvent &e) override;

private:
	UiContext &ui;
	std::unique_ptr<BreathColumn> habits; // of the track that is shown
	int module = -1;
	bool folded = false;
	juce::Rectangle<int> title;
	IconButton close, unfold, lock, find;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PhraseAirHead)
};
