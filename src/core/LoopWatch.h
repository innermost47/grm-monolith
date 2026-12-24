// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/LoopTurn.hpp"
#include "models/SequencerData.h"

namespace instrument
{
	// Tells when a loop is about to turn, once each time, so that what is written then is heard from its first note. On the thread of the
	// interface, asked several times within LEAD.
	class LoopWatch
	{
	public:
		static LoopTurn ofTrack(const SequencerData &data, int track); // the pattern it shows, while it is heard
		static LoopTurn ofScene(const SequencerData &data);
		static LoopTurn ofBar(const SequencerData &data);

		void restart(const LoopTurn &now); // what is asked now has been done for the loop to come
		bool due(const LoopTurn &now);	   // it nearly ends or, if that went by unseen, it has turned

	private:
		static constexpr double LEAD = 0.06; // s
		bool told = false;
		double last = 0.0;
	};
}
