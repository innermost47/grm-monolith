// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/speech/MouthStance.h"
#include "core/player/speech/Diction.h"
#include "core/player/speech/SpokenSounds.h"

namespace instrument
{
	namespace
	{
		constexpr double COMES = 0.15, STAYS = 0.3; // s: long enough for the slowest organ
		constexpr int MIDDLE = 300;					// ms
	}

	MouthStance::MouthStance() : network(std::make_unique<OrganNetwork>()), mouth(std::make_unique<Diction>()) {}
	MouthStance::~MouthStance() = default;

	const MouthOrder &MouthStance::of(int person, const Syllable::Sound &sound, const MouthGesture &held)
	{
		if (who == person && last == sound && knobs == held)
			return order;
		who = person;
		last = sound;
		knobs = held;
		mouth->start(person, *network);
		mouth->hold(held);
		const int which = sound.which < 0 ? Diction::MOUTH_ITSELF : sound.which;
		if (sound.which >= 0 && !SpokenSounds::at(which).vowel) // between two vowels of this mouth
			mouth->say({Diction::MOUTH_ITSELF, 0.0, COMES});
		mouth->say({which, sound.which >= 0 && !SpokenSounds::at(which).vowel ? COMES : 0.0, COMES + STAYS, false, sound.placed, sound.spot});
		for (int ms = 0; ms < MIDDLE; ++ms)
			order = mouth->next({});
		return order;
	}
}
