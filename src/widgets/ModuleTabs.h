// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <memory>
#include <vector>
#include "UiContext.h"

// The modules by name, with the instrument each one is, to choose the one a view shows.
class ModuleTabs final : public juce::Component, private FrameClock::Listener
{
public:
	explicit ModuleTabs(UiContext &context);
	~ModuleTabs() override;

	std::function<void(int)> onChoose; // the view already remembers it
	void resized() override;
	static juce::String instrumentOf(juce::AudioProcessorValueTreeState &state, int module);
	static constexpr int HEIGHT = 46;

private:
	class Tab;
	void frame(double elapsedSeconds) override;
	UiContext &ui;
	std::vector<std::unique_ptr<Tab>> tabs;
	int shown = -1;
};
