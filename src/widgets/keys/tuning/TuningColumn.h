// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include "widgets/modules/ModuleTabs.h"

// How the modules are tuned: their letters, All under them, and the scale of the one that is chosen, or of the four of them at once.
class TuningColumn final : public juce::Component, private FrameClock::Listener
{
public:
	static constexpr int WIDTH = 68;
	explicit TuningColumn(UiContext &context);
	~TuningColumn() override;
	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	void frame(double elapsedSeconds) override;
	void showScale();
	UiContext &ui;
	ModuleTabs letters;
	juce::TextButton every{"All"};
	std::unique_ptr<juce::Component> scale;
	int shown = -1; // the module, or EVERY
};
