// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/keys/KeysColumn.h"
#include "PluginProcessor.h"
#include "core/modules/InstrumentBuilder.h"
#include "core/modules/ParameterRegistry.h"
#include "core/winds/BreathKnobs.hpp"
#include "core/winds/VocalConstants.hpp"
#include "models/bodies/ExciterType.hpp"

using instrument::KeyMeaning;

namespace
{
	ui::ChoiceButton shown(KeyMeaning meaning, bool sings)
	{
		const auto value = static_cast<int>(meaning);
		switch (meaning)
		{
		case KeyMeaning::Pads:
			return {value, ui::IconId::keysPads, "Pads: the keys strike the head, each at its own place, from C1"};
		case KeyMeaning::Holes:
			return {value, ui::IconId::keysHoles, "Finger holes: one pipe, that each key makes shorter"};
		case KeyMeaning::Pipes:
			return {value, ui::IconId::keysPipes, "One pipe a note, as on a panpipe"};
		case KeyMeaning::Harmonics:
			return {value, ui::IconId::keysHarmonics, "One pipe, no holes: each key takes the nearest harmonic of it, by the breath alone"};
		case KeyMeaning::Mouth:
			return {value, ui::IconId::keysMouth, "A mouth: from C1 the places where it shuts, from C2 the vowels that open it, from C3 the melody. It says words, so it takes the style that has them."};
		case KeyMeaning::Words:
			return {value, ui::IconId::keysWords, "Words: each key sings the next syllable of the song, as it is written in its Voice roll. It takes the style that has words."};
		default:
			return {value, ui::IconId::keysNotes, sings ? "Notes: every key sings" : "Notes: the head is tuned to each key"};
		}
	}

	// What a controller moves to choose it.
	const char *knobOf(KeyMeaning meaning)
	{
		return meaning == KeyMeaning::Words ? instrument::vocal::WORD_KEYS_ID : meaning == KeyMeaning::Mouth ? instrument::vocal::MOUTH_KEYS_ID : meaning == KeyMeaning::Pipes ? instrument::flutes::PIPES_ID : meaning == KeyMeaning::Holes || meaning == KeyMeaning::Harmonics ? instrument::flutes::NATURAL_ID : "keytrack";
	}
}

KeysColumn::KeysColumn(UiContext &context, ModuleControlWatcher &watched, int m) : ui(context), watcher(watched), module(m), well(ui::moduleColour(m))
{
	well.setName(instrument::ParameterRegistry::modulePrefix(m) + "keys");
	setName(well.getName() + "_icons");
	well.onChoose = [this](int value)
	{
		if (value == well.getChoice())
			return;
		const instrument::KnobWriter knobs(ui.state, instrument::ParameterRegistry::modulePrefix(module), &ui.processor.knobRests());
		ui.processor.edits().changeSound([&] { instrument::InstrumentBuilder::keys(knobs, static_cast<KeyMeaning>(value)); }, 1u << module);
		refresh();
	};
	well.addMouseListener(this, true);
	addAndMakeVisible(well);
}

void KeysColumn::refresh()
{
	std::vector<ui::ChoiceButton> all;
	for (const auto meaning : watcher.keyMeanings())
		all.push_back(shown(meaning, watcher.exciter() == instrument::ExciterVoice));
	well.offer(std::move(all));
	well.light(static_cast<int>(watcher.keyMeaning()));
}

void KeysColumn::mouseDown(const juce::MouseEvent &e)
{
	if (!e.mods.isPopupMenu() || !ui.learn)
		return;
	for (const auto meaning : watcher.keyMeanings())
		if (auto *one = well.button(static_cast<int>(meaning)); one == e.eventComponent)
			return ui.learn(instrument::ParameterRegistry::modulePrefix(module) + knobOf(meaning), one);
}
