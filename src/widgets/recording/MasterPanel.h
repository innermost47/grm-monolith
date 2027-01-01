// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/recording/TakeLibrary.h"
#include "widgets/projects/FileQuestion.h"
#include "widgets/recording/FilmButton.h"
#include "widgets/recording/LiveWave.h"
#include "widgets/recording/RecordButton.h"
#include "widgets/recording/TakeList.h"
#include "widgets/shell/MenuPill.h"
#include "widgets/shell/UiContext.h"

namespace instrument
{
	struct StandaloneSession;
}

// Beside the strips of the mixer when the master is chosen: records what is heard, and keeps the takes at hand.
class MasterPanel final : public juce::Component, private FrameClock::Listener
{
public:
	explicit MasterPanel(UiContext &context);
	~MasterPanel() override;

	void paint(juce::Graphics &g) override;
	void resized() override;
	void visibilityChanged() override;

private:
	void frame(double elapsedSeconds) override;
	void refresh();		// what is shown, from what is
	void look();		// at the folder
	void turn();		// starts or stops
	void turnFilm();
	bool follow();		// the film: whether something of it changed
	juce::String filmWords() const; // while it is filmed, or finished
	void open(const juce::File &take); // in the editor
	void remove(const juce::File &take);
	void rename(const juce::File &take, const juce::String &name);
	void say(const juce::String &text);
	void chooseFormat();
	void chooseOrder();
	void chooseFolder();
	void takeMenu(const juce::File &take);
	juce::String project() const;
	juce::String freeTime() const;
	bool low() const { return getHeight() < LOW; } // the mixer is folded: everything on two lines

	static constexpr int LOW = 150;
	UiContext &ui;
	instrument::StandaloneSession *alone; // null in a host
	instrument::TakeLibrary library;
	RecordButton record;
	FilmButton film;
	MenuPill format{"Take format"}, folder{"Take folder"};
	IconButton order{ui::IconId::sort, "Order of the takes"}, filmed{ui::IconId::exportFile, "Show the film in its folder"};
	TakeList takes;
	LiveWave wave;
	FileQuestion files;
	juce::Label told; // a problem, or what an empty list has to say
	juce::Rectangle<int> clock, free;
	juce::String time, space, trouble, news, shown;
	juce::File opened; // in the editor
	int seen = -1, ended = -1, listed = 0, exported = -1, filming = 0; // exported: its percents, -1 at rest; filming: what was last seen of the film
	bool running = false, listening = false;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MasterPanel)
};
