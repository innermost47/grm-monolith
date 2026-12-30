// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/pages/SettingsPage.h"
#include "widgets/pages/TarabStrip.h"

// The sympathetic strings under the frets: their raga, their own tuning, how they are heard and what plucks them.
class TarabPage final : public SettingsPage
{
public:
	TarabPage(UiContext &context, ModuleControlWatcher &watcher, int module);
	void refresh() override;

private:
	std::unique_ptr<SitarKeySet> keys;
	TarabStrip *strip = nullptr;
	std::vector<SitarKeyMenu *> sweeps;
	ParamSwitch *solo = nullptr, *play = nullptr, *sweep = nullptr, *automatic = nullptr;
	ParamKnob *level = nullptr, *gap = nullptr;
	juce::TextButton *toRaga = nullptr;
};
