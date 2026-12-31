// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/engine/CoreConstants.hpp"
#include "models/drones/DronePlay.hpp"
#include "widgets/knobs/ParamWatch.h"
#include "widgets/shell/UiContext.h"

// Where the drones of every module stand: the keys that start them, and the notes they hold.
class DroneMarks
{
public:
	static constexpr int NOBODY = -1;
	explicit DroneMarks(UiContext &context);

	bool moved(); // since the last look
	int moduleOfKey(int key) const { return byKey[static_cast<std::size_t>(key)]; }
	int moduleOfNote(int note) const { return byNote[static_cast<std::size_t>(note)]; } // that holds it, sounding or not
	bool sounds(int key) const; // one that this key starts

private:
	void read();
	UiContext &ui;
	ParamWatch watch;
	std::array<instrument::DronePlay, instrument::NUM_MODULES> plays;
	std::array<int, instrument::MIDI_KEY_COUNT> byKey{}, byNote{};
	std::array<unsigned, instrument::NUM_MODULES> sounding{};
};
