// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include "../models/SequencerData.h"
#include "IconButton.h"
#include "LoadView.h"
#include "MetronomeView.h"
#include "RecordMenu.h"
#include "Segments.h"
#include "SongPlaceView.h"
#include "UiContext.h"

// Time and the past, at the top: undo, play, tempo, bar signature, and whether the keys play notes or scenes. Inside a host
// the host's transport is the master: play and tempo only show it.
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
	juce::TextButton feel{"Feel"};
	MetronomeView metronome;
	SongPlaceView place;
	std::unique_ptr<juce::TextButton> link;
	int shownPeers = -2;
	juce::Slider tempo;
	juce::ComboBox meter;
	juce::TextButton triplets{"T"};
	Segments keys;
	LoadView load;
	juce::ParameterAttachment keysLink;
	float shownTempo = 0.0f;
	bool shownPlaying = false, shownRecording = false, shownTriplets = false;
	int shownMeter = -1, shownHostMeter = -1;
};
