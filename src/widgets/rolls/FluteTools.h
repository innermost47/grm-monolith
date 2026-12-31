// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include "models/winds/FluteFingers.hpp"
#include "widgets/shell/UiContext.h"

// Over the notes of a flute roll: the two brushes of the breath, and whether the notes stand where they sound or where the fingers are.
class FluteTools final : public juce::Component
{
public:
	enum class Brush { None, Climb, Vibrato };
	explicit FluteTools(UiContext &context);

	void refresh(bool flute, const instrument::FluteFingers &fingers, bool locked); // locked: the breath
	Brush brush() const;
	bool folds() const; // on the fingerings of one stage
	int width() const;	// px it takes
	std::function<void()> onFold;

	void resized() override;

private:
	void choose(juce::TextButton &wanted);
	UiContext &ui;
	bool holes = false;
	juce::TextButton climb{"Climb"}, vibrato{"Vibrato"}, octave{"One octave"};
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FluteTools)
};
