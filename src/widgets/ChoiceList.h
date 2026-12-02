// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "../core/ParameterRegistry.h"

// Fills combo boxes with a choice parameter's items, as declared once in the ParameterRegistry.
class ChoiceList
{
public:
	static void fill(juce::ComboBox &combo, const juce::String &paramId)
	{
		for (const auto &def : instrument::ParameterRegistry::definitions())
		{
			if (paramId == juce::String(def.id))
			{
				for (int i = 0; i < static_cast<int>(def.choices.size()); ++i)
					combo.addItem(def.choices[static_cast<size_t>(i)], i + 1);
				return;
			}
		}
	}
};
