// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <memory>
#include "core/gestures/GesturePreview.h"
#include "light/LightBoard.h"
#include "models/window/Look.hpp"
#include "services/UpdateChecker.h"
#include "style/Theme.hpp"
#include "widgets/shell/Desk.h"
#include "widgets/knobs/LearnMark.h"
#include "widgets/shell/Modal.h"
#include "widgets/projects/ProjectFlow.h"
#include "widgets/shell/WindowSize.h"
#include "widgets/home/HomePanel.h"
#include "widgets/visit/Visit.h"
#include "widgets/shell/TipWindow.h"
#include "widgets/shell/UiContext.h"

class GrmMonolithAudioProcessor;

// The window: its size, its keys, its dialogs and its look. What it shows is the Desk.
class GrmMonolithPluginEditor : public juce::AudioProcessorEditor
{
public:
	GrmMonolithPluginEditor(GrmMonolithAudioProcessor &p, juce::File sizeFile = {});
	~GrmMonolithPluginEditor() override;

	void paint(juce::Graphics &g) override;
	void resized() override;
	// The Standalone's space bar plays and stops, as in a DAW (the editor takes the keyboard there only).
	bool keyPressed(const juce::KeyPress &key) override;
	bool keyStateChanged(bool isKeyDown) override;
	void parentHierarchyChanged() override;
	void mouseEnter(const juce::MouseEvent &) override { dress(); }
	void toggleFullScreen();
	void syncFullScreen();
	void dressWindow(); // the title bar of the standalone wears the look of the project
	void frame(double timestampSec); // one screen refresh
	UiContext &shared() { return context; }

	// A newer release of the plugin, told in a dialog over the window (UpdateChecker finds it, once per host).
	void showUpdate(const instrument::Release &release);
	// Shows a dialog over the window, in place of the one shown (freed at the next frame, never from its button).
	void presentDialog(std::unique_ptr<Modal> shown);
	void showHome(bool welcome = false);
	void closeHome();
	void sessionChanged(); // another project, a song
	void showVisit(); // the first one, or again from the home
	void closeVisit(bool giveBack); // the view it was opened on
	void openProject(const juce::File &file); // the application was started with it
	void requestStandaloneClose(std::function<void()> finish);

private:
	static constexpr int MIN_WINDOW_WIDTH = 600, MIN_WINDOW_HEIGHT = 320, MAX_WINDOW_SIZE = 8192;
	static constexpr int DISPLAY_MARGIN_X = 80, DISPLAY_MARGIN_Y = 100;
	static constexpr int TOOLTIP_DELAY_MS = 400;
	static constexpr double MIDI_LEARN_BLINK_SECONDS = 0.7;

	void dress(); // this window's look, before anything of it is drawn: another instance may have worn its own
	void buildDesk();
	bool playLetter(const juce::KeyPress &key); // of the computer's keyboard
	void followLetters();
	void refreshDialog();
	void readSizePreference();
	void showMidiLearnMenu(const juce::String &parameterId, juce::Component *target);
	bool isFullScreen() const;
	float scale() const { return std::min(getWidth() / static_cast<float>(Desk::WIDTH), getHeight() / static_cast<float>(Desk::HEIGHT)); }
	WindowSize windowSize();

	GrmMonolithAudioProcessor &processor;
	const juce::File sizePreference;
	juce::Rectangle<int> initialSize;
	instrument::GesturePreview gestures;
	instrument::SequencePreview sequence;
	ModuleViews modules;
	FrameClock frames;
	instrument::light::LightBoard light;
	UiContext context;
	instrument::LookValues look;
	double lastFrame = 0.0, blinkAge = 0.0;
	juce::Component contentRoot;
	std::unique_ptr<ProjectFlow> project; // of the standalone; none inside a DAW
	LearnMark learnMark; // of the button that waits for its pad
	std::unique_ptr<Desk> desk;
	std::unique_ptr<HomePanel> home, retiredHome;
	std::unique_ptr<Visit> visit, retiredVisit;
	std::unique_ptr<Modal> dialog, retiredDialog; // the dialog shown; one closed, freed at the next frame
	bool welcomed = false, projectChanged = false;
	int knownRoutes = -1;
	juce::SharedResourcePointer<UpdateChecker> updates;
	juce::Component tips; // over everything: a tip grows with the window, and keeps its size in a small one
	TipWindow tooltipWindow{&tips, TOOLTIP_DELAY_MS, context.tips};
	juce::VBlankAttachment vblankAttachment;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GrmMonolithPluginEditor)
};
