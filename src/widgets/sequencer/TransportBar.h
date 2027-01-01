// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include "models/sequencer/SequencerData.h"
#include "widgets/shell/IconButton.h"
#include "widgets/mix/LoadView.h"
#include "widgets/sequencer/MetronomeView.h"
#include "widgets/sequencer/RecordMenu.h"
#include "widgets/knobs/Segments.h"
#include "widgets/sequencer/SongPlaceView.h"
#include "widgets/shell/UiContext.h"

// Time and the past, at the top: undo, play, tempo, bar signature, Inside a host the host's transport is
// the master: play and tempo only show it, and the MIDI keys play notes or launch scenes.
class TransportBar final : public juce::Component, private FrameClock::Listener
{
public:
	explicit TransportBar(UiContext &context);
	~TransportBar() override;

	bool togglePlay(); // false inside a host
	int preferredWidth() const;
	std::function<void()> onUndone; // the window must read everything again

	void paint(juce::Graphics &g) override;
	void resized() override;
	void mouseDown(const juce::MouseEvent &e) override;

private:
	void frame(double elapsedSeconds) override;
	void refresh();
	void followLink();
	void setTiming(const std::function<void(instrument::SceneTiming &)> &change);

	UiContext &ui;
	instrument::SequencerData &data;
	const bool host;
	IconButton undo, redo, play, record;
	RecordMenu recordMenu;
	MetronomeView metronome;
	SongPlaceView place;
	std::unique_ptr<juce::TextButton> link;
	int shownPeers = -2;
	juce::Slider tempo;
	juce::ComboBox meter;
	juce::TextButton triplets{"T"};
	Segments keys; // inside a host only
	juce::Label played; // what they do, in words
	LoadView load;
	juce::ParameterAttachment keysLink;
	float shownTempo = 0.0f;
	bool shownPlaying = false, shownRecording = false, shownTriplets = false;
	int shownMeter = -1, shownHostMeter = -1;
};
