// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "widgets/modules/ModuleDisc.h"

// The look of the project: a skin for the window, and for each module its own, mixed at will.
class LookPage final : public juce::Component, private FrameClock::Listener
{
public:
	explicit LookPage(UiContext &context);
	~LookPage() override;
	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	void frame(double elapsedSeconds) override;
	void refresh();
	struct Column
	{
		std::unique_ptr<ModuleDisc> picture;
		juce::ComboBox skin;
		juce::Rectangle<int> bounds;
	};
	UiContext &ui;
	juce::ComboBox window;
	juce::TextButton same{"Same for every module"};
	std::vector<std::unique_ptr<Column>> columns;
	instrument::LookValues shown;
};
