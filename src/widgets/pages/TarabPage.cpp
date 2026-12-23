// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "TarabPage.h"
#include "../../core/TarabTuning.h"

using namespace instrument;

TarabPage::TarabPage(UiContext &context, ModuleControlWatcher &watched, int m) : SettingsPage(context, watched, m)
{
	keys = std::make_unique<SitarKeySet>(ui, prefix, [this]
	{
		for (auto *menu : sweeps)
			menu->refreshKey();
		if (strip != nullptr)
			strip->refreshKeys();
	});
	section({}, 4, 7);
	call("Tarab");
	toggle(tarab::ENABLE_ID, "Tarab", "Thirteen strings under the frets that sound by sympathy");
	level = &knob(tarab::LEVEL_ID, "Pickup", "Close pickup on the sympathetic strings. Mute leaves the bridge return. Double-click: unity.");
	level->getSlider().textFromValueFunction = [](double db) { return db <= -tarab::PICKUP_LIMIT_DB ? juce::String("Mute") : juce::String(db, 1) + " dB"; };
	level->getSlider().updateText();
	solo = &toggle(tarab::SOLO_ID, "Alone", "Hear only the sympathetic strings of this module");
	play = &toggle(tarab::PLAY_ID, "Keys pluck", "Pluck the sympathetic strings with the little fingernail, each by its key");
	sweep = &toggle(tarab::SWEEP_ID, "Sweep", "One little-finger stroke across the strings for each press of the two sweep keys");
	automatic = &toggle(tarab::AUTO_ID, "By velocity", "A stronger key sweeps faster. Off, the time between two strings is set by hand.");
	gap = &knob(tarab::GAP_ID, "Time apart", "Time from one string to the next. Silent strings still take time to cross.");
	menu(tarab::RAGA_ID, "Raga");
	auto &sa = menu(tarab::TONIC_ID, "Sa");
	sa.setPitches(0);
	for (int i : {sitar::ROW - 2, sitar::ROW - 1})
		sweeps.push_back(&menu(std::make_unique<SitarKeyMenu>(ui, module, *keys, i), i == sitar::ROW - 2 ? "Sweep forward" : "Sweep back"));
	auto made = std::make_unique<TarabStrip>(ui, module, *keys);
	strip = made.get();
	fill(std::move(made), 150, 460);
	section({});
	call("Reset");
	toRaga = &button("Every string to the raga", [this] { strip->followRaga(); });
	button("Usual keys", [this] { keys->reset(sitar::ROW - 2, sitar::COUNT); });
	for (const auto *id : {tarab::RAGA_ID, tarab::TONIC_ID, tarab::ENABLE_ID, tarab::SWEEP_ID, tarab::AUTO_ID})
		follow(id);
	for (int i = 0; i < tarab::CAPACITY; ++i)
		follow(juce::String(TarabTuning::wireId(i)));
	refresh();
}

void TarabPage::refresh()
{
	strip->setRaga(read(tarab::RAGA_ID), read(tarab::TONIC_ID));
	const bool on = read(tarab::ENABLE_ID) != 0;
	toRaga->setEnabled(strip->isRetuned());
	level->setEnabled(on && strip->sounding() > 0);
	solo->setEnabled(level->isEnabled());
	play->setEnabled(on);
	sweep->setEnabled(on);
	automatic->setEnabled(on && read(tarab::SWEEP_ID) != 0);
	gap->setEnabled(automatic->isEnabled() && read(tarab::AUTO_ID) == 0);
}
