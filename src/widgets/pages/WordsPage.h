// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/pages/SettingsPage.h"

// How whoever sings words says them: the work of the tongue, of the lips, of the teeth and of the belly (SpeechManner).
class WordsPage final : public SettingsPage
{
public:
	WordsPage(UiContext &context, ModuleControlWatcher &watcher, int module);
	void refresh() override { refreshKnobs(); }
};
