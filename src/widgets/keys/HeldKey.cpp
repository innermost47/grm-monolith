// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/keys/HeldKey.h"
#include "PluginProcessor.h"

HeldKey::HeldKey(UiContext &context, int module) : ui(context), player(module) { ui.frames.add(this); }

HeldKey::~HeldKey()
{
	ui.frames.remove(this);
	lift();
}

void HeldKey::press(int note, float velocity, double seconds, const instrument::StepTouch &touch)
{
	lift();
	ui.processor.screenKeys().play(note, velocity, player, touch);
	held = note;
	age = 0.0;
	until = seconds;
}

void HeldKey::slide(int note, float velocity)
{
	const int last = std::exchange(held, note);
	if (last == note)
		return;
	ui.processor.screenKeys().play(note, velocity, player);
	if (last >= 0)
		ui.processor.screenKeys().play(last, 0.0f, player);
	else
		age = 0.0;
	until = 0.0;
}

void HeldKey::lift()
{
	until = 0.0;
	if (const int note = std::exchange(held, -1); note >= 0)
		ui.processor.screenKeys().play(note, 0.0f, player);
}

void HeldKey::letGo(double least)
{
	if (age >= least)
		lift();
	else
		until = least;
}

void HeldKey::frame(double elapsedSeconds)
{
	age += elapsedSeconds;
	if (held >= 0 && until > 0.0 && age >= until)
		lift();
}

void HeldKey::playOn(int module)
{
	if (module != player)
		lift();
	player = module;
}
