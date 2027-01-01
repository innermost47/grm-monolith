// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/sequencer/tracks/TrackKnobs.h"
#include "PluginProcessor.h"
#include "core/gestures/GestureTargets.h"
#include "core/winds/BreathHandConstants.hpp"
#include "core/winds/FluteConstants.hpp"
#include "core/rolls/NoteTraits.h"
#include "core/gestures/PhraseLane.h"
#include "core/modules/ParameterRegistry.h"
#include "models/window/ChoiceIconSet.hpp"
#include "models/bodies/ExciterType.hpp"
#include "style/IconLibrary.h"

using instrument::GestureTargets;

namespace
{
	juce::String idOf(int track, int target) { return instrument::ParameterRegistry::modulePrefix(track) + instrument::PhraseLane::id(target); }
}

float TrackKnobs::travel(int target) const
{
	if (target == instrument::BREATH_LANE)
		return static_cast<float>(instrument::breathhand::ASKED);
	const auto *value = ui.state.getRawParameterValue(idOf(track, target));
	return value != nullptr ? GestureTargets::travel(target, value->load()) : 0.0f;
}

std::vector<instrument::LaneLevel> TrackKnobs::levels(int target) const
{
	if (!instrument::ofMouth(target))
		return {};
	std::vector<instrument::LaneLevel> all{{travel(target), target == instrument::BREATH_LANE ? "As the note asks" : "", true}};
	if (const auto &module = ui.modules.of(track); target == instrument::BREATH_LANE && module.isFlute())
	{
		const bool stopped = module.body() == instrument::GEOM_CLOSED_TUBE;
		all.push_back({static_cast<float>(instrument::flutes::CLIMBS_AT[stopped]), module.keyMeaning() == instrument::KeyMeaning::Harmonics ? "The next harmonic"
			: stopped ? "A twelfth up" : "An octave up", false});
	}
	return all;
}

juce::String TrackKnobs::describe(int target, float travel) const
{
	const juce::String label = control(target).label;
	if (GestureTargets::isSwitch(target))
		return label + (travel >= 0.5f ? " on" : " off");
	return label + " " + valueText(target, travel);
}

juce::String TrackKnobs::valueText(int target, float travel) const
{
	const auto *parameter = ui.state.getParameter(idOf(track, target));
	return (parameter != nullptr ? ui::formatCompactSliderValue(GestureTargets::value(target, travel), parameter->getLabel())
											   : juce::String(juce::roundToInt(100.0f * travel)) + " %");
}

instrument::NoteVoice TrackKnobs::voice() const
{
	instrument::NoteVoice voice;
	for (const int target : instrument::NoteTraits::SHOWN)
		if (control(target).heard)
			voice.rest[static_cast<std::size_t>(target)] = travel(target);
	const juce::String exciter = juce::String(instrument::ParameterRegistry::modulePrefix(track)) + "exciter";
	voice.struck = !instrument::drivesHeldNote(juce::roundToInt(ui.state.getRawParameterValue(exciter)->load()));
	voice.pitched = instrument::place::isModule(track) && ui.modules.of(track).choosesVoicing() && ui.modules.of(track).followsNotes();
	if (const auto *route = ui.state.getRawParameterValue(juce::String(instrument::ParameterRegistry::modulePrefix(track)) + instrument::SEQ_ROUTE_ID))
		voice.sequenced = route->load() >= 0.5f;
	voice.fades = ui.light[track].fades;
	voice.breathes = instrument::place::isModule(track) && ui.modules.of(track).blows();
	if (const auto *mode = ui.state.getRawParameterValue(juce::String(instrument::ParameterRegistry::modulePrefix(track)) + "voicing"))
		voice.mode = ui.modules.of(track).heardVoicing(static_cast<instrument::Voicing>(juce::roundToInt(mode->load())));
	if (instrument::place::isModule(track))
		voice.tuned = ui.modules.shiftsOf(track);
	voice.secondsPerQuarter = 60.0 / juce::jmax(1.0f, ui.processor.getSequencerData().displayedTempo());
	return voice;
}

void TrackKnobs::fill(juce::PopupMenu &menu, const instrument::Phrase &phrase, int selected) const
{
	const auto &icons = IconLibrary::getInstance();
	for (int t = instrument::LfoNone + 1; t < instrument::PHRASE_LANES; ++t)
	{
		if (!instrument::hasCurve(t))
			continue;
		const auto knob = control(t);
		const bool drawn = !phrase.curve(t).empty();
		if (!knob.heard && !drawn)
			continue;
		juce::PopupMenu::Item item(juce::String(knob.label) + (drawn ? juce::String::fromUTF8("  \xe2\x80\xa2") : juce::String()));
		item.setID(t).setTicked(t == selected);
		item.colour = juce::Colour(knob.heard ? ui::palette().warmWhite : ui::palette().mediumGrey);
		auto image = std::make_unique<juce::DrawablePath>();
		if (const auto *icon = icons.find(ui::targetIcon(knob.meaning)))
			image->setPath(icon->outline);
		image->setFill(item.colour);
		item.image = std::move(image);
		menu.addItem(item);
	}
}
