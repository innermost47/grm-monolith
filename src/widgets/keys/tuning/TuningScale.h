// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "widgets/modules/ModuleControlWatcher.h"
#include "widgets/knobs/ParamKnob.h"
#include "widgets/knobs/ParamMenu.h"
#include "widgets/keys/tuning/TuningMenu.h"

// The scale one module plays: its name, the note it is counted from, and its twelve notes, C at the bottom, each with how far
// it sits from equal temperament.
class TuningScale final : public juce::Component, private FrameClock::Listener
{
public:
	TuningScale(UiContext &context, int module);
	~TuningScale() override;
	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	void frame(double elapsedSeconds) override;
	void layNotes(int tonic); // the knob of a note is that of its degree above the tonic
	void refresh();

	UiContext &ui;
	const juce::String prefix;
	const juce::Colour colour;
	TuningMenu profile;
	ParamMenu tonic;
	std::vector<std::unique_ptr<ParamKnob>> notes; // from C
	int laidOn = -1;
	ModuleControlWatcher watcher;
};
