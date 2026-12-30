// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/modules/ModuleControlWatcher.h"
#include "widgets/knobs/Segments.h"
#include "widgets/shell/UiContext.h"

// What the keys are to a struck head: notes it is tuned to, or pads, each with its place between the centre and the rim.
class DrumKeys final : public juce::Component
{
public:
	DrumKeys(UiContext &context, ModuleControlWatcher &watcher, int module);
	void refresh();
	void resized() override;

	static constexpr int WIDTH = 200, HEIGHT = 28;

private:
	enum { Notes, Pads };
	void choose(int meaning);

	UiContext &ui;
	ModuleControlWatcher &watcher;
	const int module;
	Segments choice{"Keys", {"Notes", "Pads"}};
};
