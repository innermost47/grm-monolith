// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include "models/speech/MouthOrder.hpp"
#include "models/speech/Syllable.hpp"

namespace instrument
{
	class Diction;
	class OrganNetwork;

	// How a mouth stands in the middle of one sound, to show it while nobody sings: worked out by the network that sings. Never by the audio.
	class MouthStance
	{
	public:
		MouthStance();
		~MouthStance();
		const MouthOrder &of(int person, const Syllable::Sound &sound, const MouthGesture &held); // held: by the player

	private:
		std::unique_ptr<OrganNetwork> network;
		std::unique_ptr<Diction> mouth;
		int who = -1;
		Syllable::Sound last;
		MouthGesture knobs;
		MouthOrder order;
	};
}
