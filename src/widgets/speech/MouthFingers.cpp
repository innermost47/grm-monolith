// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/speech/MouthFingers.h"
#include <algorithm>
#include "PluginProcessor.h"
#include "core/player/speech/MouthTable.h"

using instrument::MouthKey;
using instrument::MouthTable;

namespace
{
	constexpr float PLAIN = 0.5f;
	constexpr double SHORT = 0.35; // s
	constexpr int OPENS_ON = MouthKey::OPENS + 5; // a
}

MouthFingers::MouthFingers(UiContext &context, int m) : ui(context), module(m) { ui.frames.add(this); }

MouthFingers::~MouthFingers()
{
	ui.frames.remove(this);
	leave();
}

void MouthFingers::press(int key, const instrument::StepTouch &touch)
{
	ui.processor.screenKeys().play(key, PLAIN, module, touch);
	if (std::find(down.begin(), down.end(), key) == down.end())
		down.push_back(key);
}

void MouthFingers::hold(int consonant)
{
	leave();
	const auto stroke = MouthTable::all().find(consonant);
	if (stroke.column == MouthTable::NONE)
		return;
	instrument::StepTouch touch;
	touch.byMouth = true;
	const unsigned ways = MouthTable::waysOf(stroke), places = MouthTable::placesOf(stroke);
	for (int key = MouthKey::FIRST; key < MouthKey::SINGS; ++key) // the way first: nothing is said twice
		if (const auto [role, which] = MouthTable::keyOf(key); role == MouthKey::Role::Way && (ways >> which & 1u) != 0)
			press(key, touch);
	for (int key = MouthKey::FIRST; key < MouthKey::OPENS; ++key)
		if (const auto [role, which] = MouthTable::keyOf(key); role == MouthKey::Role::Place && (places >> which & 1u) != 0)
			press(key, touch);
	shut = true;
}

void MouthFingers::open(instrument::VowelSpot at)
{
	if (shut || left > 0.0)
		leave();
	instrument::StepTouch touch;
	touch.byMouth = touch.placed = true;
	touch.vowel = at;
	press(OPENS_ON, touch);
}

void MouthFingers::letGo()
{
	if (!shut)
		return leave();
	shut = false;
	instrument::StepTouch touch;
	touch.byMouth = true;
	press(OPENS_ON, touch);
	left = SHORT;
}

void MouthFingers::leave()
{
	for (const int key : down)
		ui.processor.screenKeys().play(key, 0.0f, module);
	down.clear();
	shut = false;
	left = 0.0;
}

void MouthFingers::frame(double elapsedSeconds)
{
	if (left > 0.0 && (left -= elapsedSeconds) <= 0.0)
		leave();
}
