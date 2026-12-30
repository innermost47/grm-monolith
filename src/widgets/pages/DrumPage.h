// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/bodies/DrumKeys.h"
#include "widgets/pads/PadBoard.h"
#include "widgets/pages/SettingsPage.h"

// A drum: the stroke of each pad, lit as it is played and free to change, and its head.
class DrumPage final : public SettingsPage
{
public:
	DrumPage(UiContext &context, ModuleControlWatcher &watcher, int module);
	void refresh() override;

private:
	DrumKeys *keys = nullptr;
	PadBoard *pads = nullptr;
};
