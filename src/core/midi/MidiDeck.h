// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <atomic>
#include "models/midi/MidiButton.hpp"
#include "models/sequencer/SequencerData.h"
#include "models/window/ViewState.hpp"
#include "core/midi/MidiButtons.h"

namespace instrument
{
	// What the buttons pressed by pads do. Whatever has to fall on time is done at once, on the audio thread; what writes notes is kept
	// for the interface (Hits), which may be a refresh late.
	class MidiDeck
	{
	public:
		MidiDeck(SequencerData &sequencer, ViewState &itsView, const MidiButtons &itsButtons) : data(sequencer), view(itsView), buttons(itsButtons) {}

		// Audio thread. `rolling`: the transport; `hosted`: it is the host's; `drones`: the tracks that play by themselves, one bit each.
		void press(const midibutton::Press &press, bool rolling, bool hosted, unsigned drones);

		// Interface: what a button that writes was asked since the last call.
		struct Hits
		{
			unsigned count = 0;
			bool held = false; // still
		};
		Hits take(int button);

	private:
		template <class Set>
		void turn(const midibutton::Press &press, bool on, Set set) const;
		SequencerData &data;
		ViewState &view;
		const MidiButtons &buttons;
		std::array<std::atomic<unsigned>, midibutton::COUNT> hits{};
		std::array<std::atomic<bool>, midibutton::COUNT> held{};
	};
}
