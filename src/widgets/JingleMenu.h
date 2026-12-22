// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "BuilderMenu.h"
#include "../core/JingleConstants.hpp"
#include "../core/ShakeConstants.hpp"
#include "../models/ExciterType.hpp"

// One bell or a set of small ones: choosing a set builds its bells and shakes them.
class JingleMenu final : public BuilderMenu
{
public:
	JingleMenu(juce::AudioProcessorValueTreeState &state, const juce::String &prefix)
		: BuilderMenu(state, prefix, instrument::jingles::PARAMETER) {}

private:
	void build(int id) override
	{
		const auto &set = instrument::jingles::SETS[id];
		knobs.set("keytrack", 0.0);
		knobs.set("exciter", instrument::ExciterShake);
		knobs.set("material", set.material);
		knobs.set("size", set.diameter);
		knobs.set("thickness", set.thickness);
		knobs.set("loss", set.loss);
		knobs.set("tilt", 0.0);
		knobs.set("force", set.force);
		knobs.set("hardness", set.grains);
		knobs.set("release", 0.0);
		knobs.set(instrument::shaking::CADENCE_ID, set.struck ? instrument::shaking::ONCE : 0);
		knobs.set("pitch", 0.0);
	}
};
