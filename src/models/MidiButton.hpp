// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/PlaceConstants.hpp"

// The buttons of the window that a pad or a pedal can press. A session knows them by their names (MidiButtons::idOf), never by these ranks.
namespace instrument::midibutton
{
	enum : int
	{
		Play,
		Record,
		DiceAll,
		DiceAuto,
		WaveRest,
		Launch, // of the first track, then the others
		Dice = Launch + place::SEATED,
		Arm = Dice + place::SEATED,
		Join = Arm + place::SEATED, // the dice of the sequencer
		Bank = Join + place::SEATED, // of scenes, A first
		Slot = Bank + SEQ_SCENE_BANKS, // of the bank that is shown
		COUNT = Slot + SEQ_SCENES_PER_BANK
	};
	constexpr int NONE = -1;
	constexpr bool isDice(int button) { return button == DiceAll || (button >= Dice && button < Arm); }
	constexpr bool isLasting(int button) { return button < Bank && button != WaveRest; } // on until it is off: it may follow the pad, or be turned over by each hit

	// What a message did to one of them.
	struct Press
	{
		int button = NONE;
		bool down = false;
	};

	// At most one edge per button, without allocating on the audio thread.
	struct Presses
	{
		std::array<Press, COUNT> events;
		int count = 0;
	};
}
