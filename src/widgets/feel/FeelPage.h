// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/feel/FeelBoard.h"
#include "widgets/feel/FeelMandala.h"

// Feel in one view, without a tab: the flower that shows all of it, and round it the settings of every module and of every input.
class FeelPage final : public juce::Component
{
public:
	explicit FeelPage(UiContext &context);
	void resized() override;
	const FeelMandala &getMandala() const { return mandala; }

private:
	FeelBoard board;
	juce::Viewport window; // of the board: it scrolls where the page is too small for its rings
	FeelMandala mandala;
};
