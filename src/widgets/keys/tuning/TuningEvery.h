// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "core/tuning/SharedTuning.h"
#include "widgets/keys/tuning/SharedNote.h"
#include "widgets/keys/tuning/TuningMenu.h"
#include "widgets/knobs/ParamWatch.h"
#include "widgets/modules/ModuleControlWatcher.h"

// The scale of every module at once, in gold: what is chosen or turned here goes to the four of them. Opening it changes nothing.
class TuningEvery final : public juce::Component, private FrameClock::Listener
{
public:
	explicit TuningEvery(UiContext &context);
	~TuningEvery() override;
	void paint(juce::Graphics &g) override;
	void resized() override;
	juce::PopupMenu tonics(); // each line does what it says

private:
	void frame(double elapsedSeconds) override;
	void refresh();

	UiContext &ui;
	const instrument::SharedTuning tuning;
	TuningMenu profile;
	MenuPill tonic;
	std::vector<std::unique_ptr<SharedNote>> notes; // from C
	ParamWatch moved;
	std::vector<std::unique_ptr<ModuleControlWatcher>> watchers;
	int rested = -1; // the module the dials rest on where they differ
};
