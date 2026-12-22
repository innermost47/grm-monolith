// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "BuilderMenu.h"
#include "../core/FluteConstants.hpp"
#include "../core/Flutes.h"
#include "../models/ExciterType.hpp"

// An organ pipe or a flute of the world: choosing one builds its bore and blows it.
class FluteMenu final : public BuilderMenu
{
public:
	FluteMenu(juce::AudioProcessorValueTreeState &state, const juce::String &prefix)
		: BuilderMenu(state, prefix, instrument::flutes::PARAMETER) {}

private:
	void build(int id) override
	{
		const auto &spec = instrument::flutes::SPECS[id];
		knobs.set("geom", spec.geom);
		knobs.set("exciter", instrument::ExciterBlow);
		knobs.set("keytrack", 1.0);
		knobs.set("size", instrument::Flutes::length(spec));
		knobs.set("thickness", spec.bore);
		knobs.set("shape", instrument::flutes::NEUTRAL_BREATH);
		knobs.set("pos", 0.0);
		knobs.set("pickup", spec.geom == instrument::GEOM_CLOSED_TUBE ? 1.0 : 0.0);
		knobs.set("force", instrument::flutes::FORCE);
		knobs.set("hardness", 0.5);
		knobs.set("pitch", 0.0);
	}
};
