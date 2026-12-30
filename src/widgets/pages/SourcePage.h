// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/pages/SettingsPage.h"

// What excites the body, in detail: the finger or the pick, the voice, or the hand that shakes.
class SourcePage final : public SettingsPage
{
public:
	SourcePage(UiContext &context, ModuleControlWatcher &watcher, int module);
	void refresh() override;

	static bool has(int exciter); // whether this exciter has settings of its own
	static juce::String nameOf(int exciter);

private:
	void makePluck();
	void makeVoice();
	void makeShake();
	void refreshPluck();
	void refreshVoice();

	const int exciter;
	ParamMenu *span = nullptr, *width = nullptr, *air = nullptr, *throat = nullptr;
};
