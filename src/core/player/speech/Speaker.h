// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/player/speech/Decimator.h"
#include "core/player/speech/Diction.h"
#include "core/player/speech/Nerves.h"
#include "core/player/speech/OpenMouth.h"
#include "core/player/voice/AirTube.h"
#include "core/player/voice/Throat.h"

namespace instrument
{
	// Someone who says words, sung or not: the nerves, the organs and what they are told to say, a throat, and the air of a mouth and a nose
	// worked out several times faster than the host plays. The breath is that of whoever they are (Player).
	class Speaker
	{
	public:
		explicit Speaker(unsigned seed) : nerves(seed + 11), throat(seed), air(seed + 5) {}
		void start(int person, double sampleRate, OrganNetwork &shared); // see Diction
		void ready() { throat.ready(); }
		Diction &says() { return diction; }
		const Diction &says() const { return diction; }
		// How the note is sung, but for what the words ask. `hold.gap`: against that of someone at ease; `hold.leak` comes over their own.
		// `length`: of their mouth, over what they were born with.
		void sing(const ThroatHold &hold, double length);
		void speaks(const SpeechManner &how); // and how clearly
		void madeOf(const VoiceFlesh &what) { flesh = what; } // before sing()
		double threshold() const { return throat.threshold(); }
		bool closed() const { return throat.closed(); }
		// One sample of the host, pushed by so many Pa: Pa, a metre away.
		double next(double bend, double push, bool inhaling);
		double flow() const { return passed; } // m^3/s, through the throat over that sample
		int sound() const { return diction.sound(); } // the one it makes now, or -1
		const MouthOrder &does() const { return *order; }
		const MouthGesture &stands() const { return opened; }

	private:
		void command();
		int who = 0, steps = 4;
		double rate = 192000.0, clock = 0.0, length = 1.0, grown = 0.0, pushed = 0.0, passed = 0.0, nerve = 1.0, nerveStep = 0.0;
		double loaded = 0.0;
		int quiet = 0, kicks = 0; // ms, since something was said, and that the belly still loads
		double leaning = 0.0, leans = 1.0, leansStep = 0.0; // of the belly on a consonant
		SpeechManner manner;
		VoiceFlesh flesh;
		double chest();
		double ribs = 0.0, heaves = 0.0, tissue[2] = {}, ringing = 0.2;
		ThroatHold held;
		Nerves nerves;
		Diction diction;
		OpenMouth opener;
		Throat throat;
		AirTube air;
		Decimator decimator;
		MouthOrder rest;
		const MouthOrder *order = &rest;
		MouthGesture opened;
		double lipTravel = 0.0; // forward travel for a hiss, independently of the opening
	};
}
