// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "widgets/knobs/AnalogSwitch.h"
#include "widgets/shell/LogoPanel.hpp"
#include "widgets/projects/ProjectFlow.h"
#include "widgets/projects/SongStart.h"
#include "widgets/shell/UiContext.h"
#include "widgets/shell/WindowSize.h"
#include "widgets/home/HomeTab.h"

// The home of the instrument, over the window: its projects, its audio and MIDI devices, its folders, its display. A DAW keeps
// the project and the devices to itself: only the rest shows there.
class HomePanel final : public juce::Component
{
public:
	// `welcome`: opened by the application as it starts. The session of the last time lies behind it, which a hand may not expect.
	HomePanel(UiContext &context, ProjectFlow *projects, WindowSize window, bool welcome = false);

	static constexpr const char *DEMOS = "Demos";

	std::function<void()> onClose; // asked by a hand, once
	std::function<void()> onSession; // another one is in the window
	std::function<void()> onVisit;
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
	const SongStart songs;
	ProjectFlow *const unsaved; // the session of the last time, when it is not in its file
	LogoPanel logo;
	std::vector<Topic> topics;
	std::unique_ptr<juce::Component> page;
	juce::String shown;
	juce::TextButton closeButton{"Close"}, visitButton{"Behind the curtain"}, resumeButton{"Resume unsaved session"};
	AnalogSwitch atStart;
	juce::Rectangle<int> atStartText, version, signature, origin;
};
