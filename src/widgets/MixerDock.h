// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "DockedPanel.h"
#include "MixerStrip.h"
#include "StripDetail.h"

// The mixer under a view: sixteen strips side by side, the modules first, and the master last.
class MixerDock final : public DockedPanel
{
public:
	explicit MixerDock(UiContext &context);

	// Tall alone under a view, lower beside another panel, folded when the three are open.
	int leastHeight() const override { return FOLDED; }
	int usualHeight(int, int panels) const override { return panels <= 1 ? 340 : panels == 2 ? 232 : FOLDED; }
	std::atomic<int> &chosenHeight() const override { return ui.view.mixerHeight; }
	ParamButton *outputButton(int module) const { return strips[static_cast<std::size_t>(module)]->getOutput(); }

	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	static constexpr int FOLDED = 122;

	UiContext &ui;
	std::vector<std::unique_ptr<MixerStrip>> strips; // the last one is the master's
	StripDetail detail;								 // between them and the master
};
