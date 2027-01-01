// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <memory>
#include <vector>
#include "widgets/shell/IconButton.h"
#include "widgets/keys/KeyboardDock.h"
#include "widgets/mapping/MappingPanel.h"
#include "widgets/mapping/MappingVeil.h"
#include "widgets/mix/MixerDock.h"
#include "widgets/shell/NavRail.h"
#include "widgets/projects/PresetBar.h"
#include "widgets/projects/ProjectBar.h"
#include "widgets/sequencer/SequencerDock.h"
#include "widgets/sequencer/TransportBar.h"
#include "widgets/keys/tuning/TuningColumn.h"

// Everything the window shows under its dialogs: the bar at the top, the views, what is docked below, the tuning. Built again
// when the look of the project changes.
class Desk final : public juce::Component
{
public:
	Desk(UiContext &context, ProjectFlow *project, std::function<void()> fullScreen); // no project inside a DAW

	void show(instrument::MainView view, int module);
	void touched(const juce::String &parameterId); // a hand is on this knob
	void undone(); // everything must be read again
	bool togglePlay() { return transport.togglePlay(); }
	void refreshPlaces(); // the view, or what is docked, has changed
	void followSession(); // it may have moved us to another view
	bool setFullScreen(bool on); // true when it changed
	void follow(double elapsedSeconds); // at every frame
	bool giveUp() { return mapping != nullptr && mapping->giveUp(); } // what the mapping waits for

	void paint(juce::Graphics &g) override;
	void resized() override;

	static constexpr int WIDTH = 1560, HEIGHT = 960;

private:
	void makePage();
	void followTake(); // the one that was open comes back with the session, and the session knows the one that is
	bool editsTake() const; // the editor of a take has the place of the view
	bool phraseTakesAll() const { return sequencer.isDocked() && sequencer.takesAll(); }
	std::vector<int> heightsOf(const std::vector<DockedPanel *> &docked, int shared) const; // px
	void take(DockedPanel &panel); // its edge comes in the hand
	void pull(DockedPanel &panel, int up); // px, from where it was taken

	UiContext &ui;
	const bool host;
	TransportBar transport;
	ProjectBar project;
	PresetBar presetBar;
	IconButton fullScreenButton;
	NavRail rail;
	TuningColumn tuning;
	SequencerDock sequencer;
	MixerDock mixer;
	KeyboardDock keyboard;
	const std::array<DockedPanel *, 3> panels{&keyboard, &mixer, &sequencer}; // from the bottom
	void followMapping(); // it opens, or goes
	std::unique_ptr<juce::Component> page;
	std::unique_ptr<MappingPanel> mapping, retiredMapping;
	std::unique_ptr<MappingVeil> veil;
	int shownView = -1;
	bool taking = false; // the page is the editor of a take
	unsigned restored = 0;
	int taken = 0, most = 0, chosenBefore = 0; // px: what the panel had when its edge was taken, what it can have, what had been chosen
};
