// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include <vector>
#include "models/modules/ParamDef.hpp"
#include "support/stage/ChangeStage.hpp"

namespace grmtest
{
	// An instrument, and what plays it.
	struct ChangeScene
	{
		std::string name;
		instrument::Settings sound;
		ChangeStage::Playing playing;
		bool whole = false; // with its other modules and its room
	};

	// Every instrument there is, and nobody has to write their list: each factory sound, each bare body, each body under the heaviest
	// strings, then each choice of a menu that makes an instrument and that none of those plays. What is added to the application is here.
	class ChangeScenes
	{
	public:
		static const std::vector<ChangeScene> &all();
		// Whether a hand would turn that knob on that instrument: the panel says it is heard (ModuleControls).
		static bool heard(const ChangeScene &scene, const instrument::ParamDef &knob);

	private:
		static std::vector<ChangeScene> build();
	};
}
