// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "KnobWriter.h"
#include "../core/JingleConstants.hpp"
#include "../models/ExciterType.hpp"

// One bell or a set of small ones: choosing a set builds its bells and shakes them.
class JingleMenu final : public juce::ComboBox
{
public:
	JingleMenu(juce::AudioProcessorValueTreeState &state, const juce::String &prefix)
		: knobs(state, prefix),
		  link(*state.getParameter(prefix + instrument::jingles::PARAMETER), [this](float value)
			{ chosen = juce::roundToInt(value); setSelectedId(chosen + 1, juce::dontSendNotification); })
	{
		const auto &parameter = *state.getParameter(prefix + instrument::jingles::PARAMETER);
		setName(parameter.getName(128));
		addItemList(parameter.getAllValueStrings(), 1);
		onChange = [this]
		{
			if (getSelectedId() > 0 && getSelectedId() - 1 != chosen)
				choose(getSelectedId() - 1);
		};
		link.sendInitialUpdate();
	}

private:
	void choose(int id)
	{
		knobs.set(instrument::jingles::PARAMETER, id);
		if (id == instrument::JingleNone)
			return;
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
		knobs.set("pitch", 0.0);
	}

	const KnobWriter knobs;
	int chosen = 0;
	juce::ParameterAttachment link;
};
