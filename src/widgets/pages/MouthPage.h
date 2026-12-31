// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/pages/SettingsPage.h"
#include "widgets/speech/ConsonantTable.h"
#include "widgets/speech/MouthFingers.h"
#include "widgets/speech/VowelBoard.h"

// All that a mouth that says words can say: its consonants, its vowels, what it says now, and whether the keys play it.
class MouthPage final : public SettingsPage, private FrameClock::Listener
{
public:
	MouthPage(UiContext &context, ModuleControlWatcher &watcher, int module);
	~MouthPage() override;
	void refresh() override;

private:
	void frame(double elapsedSeconds) override;
	MouthFingers fingers;
	ConsonantTable *consonants = nullptr;
	VowelBoard *vowels = nullptr;
};
