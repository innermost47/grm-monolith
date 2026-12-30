// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/feel/FeelMigration.h"
#include "core/feel/FeelConstants.hpp"
#include "core/modules/ParameterRegistry.h"
#include "core/modules/PlaceConstants.hpp"
#include "core/scenes/SavedParameters.h"

namespace instrument
{
	void FeelMigration::bringOver(juce::XmlElement &parameters, juce::XmlElement *sequencer)
	{
		if (sequencer == nullptr)
			return;
		constexpr unsigned EVERY_MODULE = (1u << NUM_MODULES) - 1u;
		const unsigned modules = sequencer->getBoolAttribute(feel::ON) ? EVERY_MODULE : riding(*sequencer);
		sequencer->removeAttribute(feel::ON);
		if (modules == 0)
			return;
		open(parameters, modules);
		openAll(*sequencer, modules);
	}

	unsigned FeelMigration::riding(const juce::XmlElement &sequencer)
	{
		unsigned modules = 0;
		for (const auto *child : sequencer.getChildIterator())
			if (!child->hasTagName("TRACK"))
				modules |= riding(*child);
			else if (const int track = child->getIntAttribute("index", -1); place::isModule(track) && child->getBoolAttribute("wave"))
				modules |= 1u << track;
		return modules;
	}

	void FeelMigration::open(juce::XmlElement &sound, unsigned modules)
	{
		SavedParameters saved(sound);
		for (int m = 0; m < NUM_MODULES; ++m)
			if (const auto id = juce::String(ParameterRegistry::modulePrefix(m)) + feel::ON; (modules >> m & 1u) != 0 && saved.find(id) == nullptr)
				saved.add(id, 1.0);
	}

	void FeelMigration::openAll(juce::XmlElement &parent, unsigned modules)
	{
		for (auto *child : parent.getChildIterator())
			if (child->hasTagName("SOUND") || child->hasTagName("INSTRUMENT"))
				open(*child, modules);
			else
				openAll(*child, modules);
	}
}
