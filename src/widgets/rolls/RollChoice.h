// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/rolls/RollKind.hpp"
#include "widgets/shell/UiContext.h"

// What plays a track, wherever it is chosen: on the cards of the roll or in the menu of its lane. Nothing written is lost by
// going from one to another.
class RollChoice
{
public:
	static instrument::RollKind of(const UiContext &ui, int track); // in the scene on the desk
	static bool isDue(const UiContext &ui, int track); // it sounds, and nobody chose
	static const char *refusal(const UiContext &ui, int track, instrument::RollKind kind); // why this track cannot take it, "" when it can
	static void take(UiContext &ui, int track, instrument::RollKind kind);

private:
	static void write(UiContext &ui, int track, instrument::RollKind kind);
};
