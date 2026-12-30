// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include "widgets/modules/ModuleTabs.h"
#include "widgets/keys/TuningScale.h"

// How the modules are tuned: their letters, and the scale of the chosen one.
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
	std::unique_ptr<TuningScale> scale;
	int shown = -1;
};
