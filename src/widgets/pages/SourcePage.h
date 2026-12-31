// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/pages/SettingsPage.h"

// What excites the body, in detail: the finger or the pick, the voice, the breath and the jet of a flute, the reed, or the hand that shakes.
class SourcePage final : public SettingsPage
{
public:
	SourcePage(UiContext &context, ModuleControlWatcher &watcher, int module);
	void refresh() override;

	static bool has(const ModuleControlWatcher &watcher); // whether what excites this body has settings of its own
	static juce::String nameOf(int exciter);

private:
	void makePluck();
	void makeVoice();
	void makeShake();
	void makeBlow();
	void makeReed();
	void makeLips();
	void refreshPluck();
	void refreshVoice();
	void refreshBlow();
	void refreshReed();

	const int exciter;
	ParamMenu *span = nullptr, *width = nullptr, *air = nullptr, *throat = nullptr, *wheel = nullptr, *bend = nullptr;
	juce::Component *vowel = nullptr, *pushing = nullptr;
	ParamSwitch *pipes = nullptr, *natural = nullptr;
};
