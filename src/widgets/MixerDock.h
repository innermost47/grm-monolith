// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "MixerStrip.h"

// The mixer under a view: sixteen strips side by side, the modules first, and the master last.
class MixerDock final : public juce::Component
{
public:
	explicit MixerDock(UiContext &context);

	// Tall alone under a view, lower beside another panel, folded when the three are open.
	static constexpr int preferredHeight(int docked) { return docked <= 1 ? 340 : docked == 2 ? 232 : 122; }
	ParamButton *outputButton(int module) const { return strips[static_cast<std::size_t>(module)]->getOutput(); }

	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	std::vector<std::unique_ptr<MixerStrip>> strips;
};
