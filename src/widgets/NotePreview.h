// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "HeldKey.h"

// The notes a hand writes in a roll or in the steps, heard as it writes them. One button says whether they are (ViewState::notesHeard).
class NotePreview
{
public:
	explicit NotePreview(UiContext &context, int module = 0) : ui(context), key(context, module) {}

	void playOn(int module) { key.playOn(module); }
	void hear(int note, float velocity, const instrument::StepTouch &touch = {});
	void move(int note, float velocity);  // the one that is held goes to another row
	void slide(int note, float velocity); // along a line that is drawn
	void letGo() { key.letGo(LEAST); }
	void once(int note, float velocity, const instrument::StepTouch &touch = {}); // without a hand that holds it

private:
	static constexpr double LEAST = 0.3; // s, the time a flute or a bow needs to speak
	bool on() const { return ui.view.notesHeard.load(); }

	UiContext &ui;
	HeldKey key;
};
