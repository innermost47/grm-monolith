// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/modules/ParameterRegistry.h"
#include "core/tuning/Tuning.h"
#include "widgets/knobs/ParamMenu.h"
#include "widgets/pages/SitarKeySet.h"

// The key that plays one gesture on the open strings, in red when another gesture has it too.
class SitarKeyMenu final : public ParamMenu
{
public:
	SitarKeyMenu(UiContext &context, int module, SitarKeySet &set, int which)
		: ParamMenu(context, juce::String(instrument::ParameterRegistry::modulePrefix(module)) + juce::String(instrument::sitar::id(which)), ui::moduleColour(module)), keys(set), gesture(which)
	{
		setPitches(0);
		nameOf = [](int note) { return juce::String(instrument::Tuning::noteName(note)); };
		write = [this](int key) { keys.assign(gesture, key); };
		refreshKey();
	}
	void refreshKey()
	{
		refresh();
		getPill().setInk(juce::Colour(keys.shared(gesture) ? ui::palette().terracottaLight : ui::palette().warmWhite));
	}

private:
	SitarKeySet &keys;
	const int gesture;
};
