// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include <JuceHeader.h>
#include "models/strings/StringsPose.hpp"
#include "widgets/shell/UiContext.h"

// The strings of a module: laid as its menus say, each moving as much as it sounds.
class StringsMotion
{
public:
	StringsMotion(UiContext &context, int module);

	bool refresh(); // reads the menus again; whether the strings are now others
	void clear() { now = {}; read.clear(); }
	void advance(float peak, double elapsedSeconds); // `peak`: of the whole module, at its output
	const ui::StringsPose &pose() const { return now; }

private:
	void lay();

	UiContext &ui;
	const int module;
	std::vector<std::atomic<float> *> menus; // what decides of them
	std::vector<float> read;				 // as they were when the strings were laid
	ui::StringsPose now;
};
