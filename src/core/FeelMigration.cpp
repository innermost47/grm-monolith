// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/FeelMigration.h"
#include "core/FeelConstants.hpp"
#include "core/ParameterRegistry.h"
#include "core/SavedParameters.h"

namespace instrument
{
	void FeelMigration::bringOver(juce::XmlElement &parameters, juce::XmlElement *sequencer)
	{
		if (sequencer == nullptr || !sequencer->getBoolAttribute(feel::ON))
			return;
		sequencer->removeAttribute(feel::ON);
		open(parameters);
		openAll(*sequencer);
	}

	void FeelMigration::open(juce::XmlElement &sound)
	{
		SavedParameters saved(sound);
		for (int m = 0; m < NUM_MODULES; ++m)
			if (const auto id = juce::String(ParameterRegistry::modulePrefix(m)) + feel::ON; saved.find(id) == nullptr)
				saved.add(id, 1.0);
	}

	void FeelMigration::openAll(juce::XmlElement &parent)
	{
		for (auto *child : parent.getChildIterator())
			if (child->hasTagName("SOUND") || child->hasTagName("INSTRUMENT"))
				open(*child);
			else
				openAll(*child);
	}
}
