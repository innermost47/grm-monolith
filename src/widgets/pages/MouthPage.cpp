// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/pages/MouthPage.h"
#include "PluginProcessor.h"
#include "core/player/speech/SpokenSounds.h"
#include "core/winds/VocalConstants.hpp"

MouthPage::MouthPage(UiContext &context, ModuleControlWatcher &watched, int m) : SettingsPage(context, watched, m), fingers(context, m)
{
	section("Consonants");
	auto table = std::make_unique<ConsonantTable>(ui::moduleColour(m));
	consonants = table.get();
	consonants->onPress = [this](int sound) { sound < 0 ? fingers.letGo() : fingers.hold(sound); };
	fill(std::move(table), 236, 330);
	section("Vowels");
	auto map = std::make_unique<VowelBoard>(ui::moduleColour(m));
	vowels = map.get();
	vowels->onDrag = [this](instrument::VowelSpot at) { fingers.open(at); };
	vowels->onLeave = [this] { fingers.leave(); };
	fill(std::move(map), 190, 300);
	section("Keys");
	toggle(instrument::vocal::MOUTH_KEYS_ID, "Mouth keys", "From C1 the places where the mouth shuts, from C2 the vowels that open it, from C3 the melody. Off, every key is a note.");
	follow(instrument::vocal::MOUTH_KEYS_ID);
	ui.frames.add(this);
	refresh();
}

MouthPage::~MouthPage() { ui.frames.remove(this); }

void MouthPage::refresh()
{
	say(2, read(instrument::vocal::MOUTH_KEYS_ID) != 0 ? "C1 to B1: a white key is a place, from the lips to the throat, a black one a way. C2 to B2: the vowels. From C3: the melody. Without a note, it speaks."
		: "Every key is a note, sung on the vowel of the mouth. As mouth keys, the piano says words.");
	repaint();
}

void MouthPage::frame(double)
{
	if (!isShowing())
		return;
	const int now = ui.processor.says(module);
	const bool vowel = now >= 0 && instrument::SpokenSounds::at(now).vowel;
	consonants->light(vowel ? -1 : now);
	vowels->light(vowel ? now : -1);
}
