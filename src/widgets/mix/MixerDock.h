// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "widgets/shell/DockedPanel.h"
#include "widgets/mix/MixerStrip.h"
#include "widgets/mix/StripDetail.h"
#include "widgets/recording/MasterPanel.h"

// The mixer under a view: sixteen strips side by side, the modules first, and the master last.
class MixerDock final : public DockedPanel, private FrameClock::Listener
{
public:
	explicit MixerDock(UiContext &context);
	~MixerDock() override;

	// Tall alone under a view, lower beside another panel, folded when the three are open.
	int leastHeight() const override { return FOLDED; }
	int usualHeight(int, int panels) const override { return panels <= 1 ? 340 : panels == 2 ? 232 : FOLDED; }
	std::atomic<int> &chosenHeight() const override { return ui.view.mixerHeight; }
	ParamButton *outputButton(int module) const { return strips[static_cast<std::size_t>(module)]->getOutput(); }

	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	static constexpr int FOLDED = 122;
	void frame(double elapsedSeconds) override;

	UiContext &ui;
	unsigned labels = 0;
	std::vector<std::unique_ptr<MixerStrip>> strips; // the last one is the master's
	StripDetail detail;								 // between them and the master
	MasterPanel master;								 // at the same place, when the master is chosen
	void showChosen();
	int chosen = -1;								 // the place whose strip is lit
	bool mastered = false;							 // or the master
};
