// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include <vector>
#include "support/stage/ChangeScenes.h"

namespace grmtest
{
	// What a change does to notes that sound, against the same notes with the old setting and with the new one: a crackle, a thump.
	class ChangeJudge
	{
	public:
		static constexpr double AT = 0.25, LASTS = 0.75;				  // s, when the setting changes under the notes, and how long one listens
		static constexpr double MOST_CRACKLE = 6.0, MOST_THUMP = 6.0; // dB over those sounds
		static constexpr double UNHEARD = -60.0;					  // dB under the loudest of the sound

		struct Fault
		{
			std::string what;
			double crackle = -200.0, thump = -200.0;
			double when = 0.0; // ms after the change, of the crackle
			double allowed = MOST_CRACKLE;
			bool heard() const { return crackle > allowed || thump > MOST_THUMP; }
		};

		static std::vector<float> still(const ChangeScene &scene) { return ChangeStage::play(scene.sound, {}, AT, 0.01, LASTS, scene.playing); }
		// `before`: the scene as it is. The steps come one after the other, `every` seconds.
		static Fault judge(const ChangeScene &scene, const std::vector<float> &before, const std::string &what, const std::vector<instrument::Settings> &steps, double every = 0.01);
		static bool report(std::vector<Fault> faults, const std::string &name); // the worst first; whether nothing is heard

	private:
		static double allowed(const std::string &what);
	};
}
