// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "PatternSelector.h"
#include "PhraseEditor.h"
#include "TrackLane.h"

// The sequencer under a view: the pattern bank, one lane a module, and the phrase of a track over them when it is opened.
class SequencerDock final : public juce::Component, private FrameClock::Listener
{
public:
	explicit SequencerDock(UiContext &context);
	~SequencerDock() override;

	// The height it asks for, whatever the number of modules.
	int preferredHeight(bool tight) const;
	std::function<void()> onHeightChange; // the phrase editor asks for more room, or gives it back
	void patternChanged();
	void touched(const juce::String &parameterId); // a knob: its curve comes under the eyes
	TrackLane &lane(int module) { return *lanes[static_cast<size_t>(module)]; }

	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	void frame(double elapsedSeconds) override;
	void refreshGrid();

	UiContext &ui;
	instrument::SequencerData &data;
	PatternSelector patterns;
	juce::TextButton page;
	IconButton dice, eraser;
	std::vector<std::unique_ptr<TrackLane>> lanes;
	PhraseEditor phraseEditor;
	instrument::SequencerGrid grid{};
	int first = 0, shownPattern = -1;
};
