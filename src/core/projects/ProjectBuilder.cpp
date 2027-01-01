// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/projects/ProjectBuilder.h"
#include "PluginProcessor.h"
#include "core/projects/DemoSongs.h"
#include "core/modules/InstrumentBuilder.h"
#include "core/gestures/KnobWriter.h"
#include "core/modules/ModulePower.hpp"
#include "core/modules/ModuleSounds.h"
#include "core/modules/ParameterRegistry.h"
#include "core/projects/SessionState.h"
#include "core/rolls/SoundRolls.h"
#include "core/projects/ViewMemory.h"

namespace instrument
{
	namespace
	{
		constexpr const char *BUILT = "strings:"; // then a StringSet: the instrument it is measured on
	}

	void ProjectBuilder::clear(const juce::XmlElement *sequencer)
	{
		auto parameters = processor.getAPVTS().copyState();
		for (const auto &def : ParameterRegistry::definitions())
			if (auto child = parameters.getChildWithProperty(APVTS_PARAM_ID, juce::String(def.id)); child.isValid())
				child.setProperty(APVTS_PARAM_VALUE, def.defaultValue, nullptr);
		processor.restore(*SessionState::compose(*parameters.createXml(), sequencer != nullptr ? *sequencer : *std::make_unique<SequencerData>()->toXml(),
												 *processor.getMappings().ofNewProject(), *ViewMemory::toXml(ViewState{}), {}, false)); // a new project: nothing of the one before, its controllers neither
		processor.getSequencerData().isPlaying.store(false);
	}

	void ProjectBuilder::settle()
	{
		processor.getPresetManager().restoreDirty(false); // first: the scene keeps this with its sound
		processor.syncSceneSound();
		processor.edits().invalidate(); // there is nothing to go back to
	}

	void ProjectBuilder::build(const ProjectStart &start)
	{
		clear(nullptr);
		auto &state = processor.getAPVTS();
		if (start.instruments.front().preset == nullptr)
		{
			const KnobWriter knobs(state, {}, &processor.knobRests());
			for (int m = 0; m < NUM_MODULES; ++m)
				for (int other = m + 1; other < NUM_MODULES; ++other)
					knobs.place(ParameterRegistry::couplingId(m, other), 0.0);
		}
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			const auto &from = start.instruments[static_cast<std::size_t>(m)];
			const KnobWriter knobs(state, ParameterRegistry::modulePrefix(m), &processor.knobRests());
			if (const auto sound = from.preset != nullptr ? ModuleSounds::ofPreset(from.preset, from.module) : std::nullopt)
			{
				ModuleSounds::apply(state, processor.knobRests(), m, *sound);
				knobs.place("pan", ProjectStarts::PANS[m]);
				SoundRolls::bring(processor.getSequencerData(), m, sound->roll);
			}
			else
			{
				const bool first = m == 0 && from.preset == nullptr;
				knobs.place("geom", first ? power::FIRST_BODIES[m] : static_cast<int>(GEOM_OFF));
				knobs.place(power::ID, first ? 1.0 : 0.0);
			}
		}
		settle();
	}

	bool ProjectBuilder::build(const DemoSong &song)
	{
		const auto xml = DemoSongs::read(song);
		const auto *sequencer = xml != nullptr ? xml->getChildByName("SEQUENCER") : nullptr;
		if (sequencer == nullptr)
			return false;
		clear(sequencer);
		auto &state = processor.getAPVTS();
		const auto place = [](const KnobWriter &knobs, const juce::XmlElement &from)
		{
			for (const auto *knob : from.getChildWithTagNameIterator("PARAM"))
				knobs.place(knob->getStringAttribute("id"), knob->getDoubleAttribute("value"));
		};
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			const KnobWriter knobs(state, ParameterRegistry::modulePrefix(m), &processor.knobRests());
			const auto *module = xml->getChildByAttribute("index", juce::String(m));
			knobs.place("geom", GEOM_OFF);
			if (module == nullptr)
				continue;
			const auto preset = module->getStringAttribute("preset");
			if (preset.startsWith(BUILT))
			{
				knobs.place("geom", GEOM_STRING);
				knobs.place("keytrack", 1.0);
				InstrumentBuilder::choose(knobs, "string_set", preset.fromFirstOccurrenceOf(BUILT, false, false).getIntValue());
			}
			else if (const auto sound = preset.isNotEmpty() ? ModuleSounds::ofPreset(preset, module->getIntAttribute("module")) : std::nullopt)
				ModuleSounds::apply(state, processor.knobRests(), m, *sound);
			place(knobs, *module);
		}
		if (const auto *room = xml->getChildByName("ROOM")) // and the threads, once the bodies are there
			place(KnobWriter(state, {}, &processor.knobRests()), *room);
		settle();
		return true;
	}
}
