// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "MusicianView.h"

// The look of the project: a skin for the window, and for each module its own skin and who plays it, mixed at will.
class LookPanel final : public juce::Component, private FrameClock::Listener
{
public:
	explicit LookPanel(UiContext &context);
	~LookPanel() override;
	void paint(juce::Graphics &g) override;
	void resized() override;
	static void open(UiContext &context);
	static constexpr int WIDTH = 860, HEIGHT = 520;

private:
	void frame(double elapsedSeconds) override;
	void refresh();
	struct Column
	{
		std::unique_ptr<MusicianView> picture;
		juce::ComboBox character, skin;
	};
	UiContext &ui;
	juce::ComboBox window;
	juce::TextButton same{"Same for every module"};
	std::vector<std::unique_ptr<Column>> columns;
	instrument::LookValues shown;
};
