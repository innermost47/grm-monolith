// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <string>
#include <vector>
#include "widgets/modules/InstrumentName.h"
#include "widgets/shell/MenuPill.h"
#include "widgets/modules/ModuleControlWatcher.h"
#include "widgets/modules/ModuleDisc.h"
#include "widgets/knobs/ParamControl.h"

// Beside the strips of the mixer, what the chosen one carries: its instrument, and what decides how it is heard before its fader.
class StripDetail final : public juce::Component, private FrameClock::Listener
{
public:
	explicit StripDetail(UiContext &context);
	~StripDetail() override;

	int getModule() const { return module; }
	std::vector<ParamControl *> getShown() const; // its knobs and its switches

	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	struct Cell
	{
		std::string suffix;
		std::unique_ptr<ParamControl> control;
	};
	void frame(double elapsedSeconds) override;
	void carry(int wanted);
	void chooseSource();
	void showSource();
	MenuPill source{"Audio source"};
	juce::Label inputLabel{"Input name"};
	juce::TextButton monitor{"Monitor inputs"};
	void refresh();
	bool belongs(const std::string &suffix) const; // to the instrument it carries now

	UiContext &ui;
	int module = -1;
	std::unique_ptr<ModuleControlWatcher> watcher;
	std::unique_ptr<ModuleDisc> disc;
	std::unique_ptr<InstrumentName> name;
	juce::TextButton focus{"Open in Focus"};
	std::vector<Cell> cells;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StripDetail)
};
