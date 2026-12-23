// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "../AnalogSwitch.h"
#include "../LogoPanel.hpp"
#include "../ProjectFlow.h"
#include "../UiContext.h"
#include "../WindowSize.h"
#include "HomeTab.h"

// The home of the instrument, over the window: its projects, its audio and MIDI devices, its folders, its display. A DAW keeps
// the project and the devices to itself: only the rest shows there.
class HomePanel final : public juce::Component
{
public:
	HomePanel(UiContext &context, ProjectFlow *projects, WindowSize window);

	std::function<void()> onClose; // asked by a hand, once
	void show(const juce::String &topic);

	void paint(juce::Graphics &g) override;
	void resized() override;
	void mouseDown(const juce::MouseEvent &e) override;
	bool keyPressed(const juce::KeyPress &key) override;

private:
	struct Topic
	{
		std::unique_ptr<HomeTab> tab;
		std::function<std::unique_ptr<juce::Component>()> make;
	};
	void add(const juce::String &name, std::function<std::unique_ptr<juce::Component>()> make);
	juce::Rectangle<int> panel() const { return getLocalBounds().withSizeKeepingCentre(1080, 660); }
	juce::Rectangle<int> sheet() const { return panel().reduced(22).withTrimmedLeft(232); }
	void close();

	UiContext &ui;
	LogoPanel logo{"GRM Monolith"};
	std::vector<Topic> topics;
	std::unique_ptr<juce::Component> page;
	juce::String shown;
	juce::TextButton closeButton{"Close"};
	AnalogSwitch atStart;
	juce::Rectangle<int> atStartText, version;
};
