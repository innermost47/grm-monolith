// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "DrumEditor.h"
#include "../core/DrumConstants.hpp"
#include "../models/ExciterType.hpp"

namespace
{
	template <typename Menu>
	Menu &filled(Menu &menu, juce::RangedAudioParameter &parameter)
	{
		menu.setName(parameter.getName(128));
		menu.addItemList(parameter.getAllValueStrings(), 1);
		return menu;
	}
}

DrumEditor::DrumEditor(juce::AudioProcessorValueTreeState &s, const juce::String &p)
	: state(s), prefix(p),
	  drumLink(*s.getParameter(p + instrument::drums::PARAMETER), [this](float value) { drum = juce::roundToInt(value); refresh(); }),
	  trackLink(*s.getParameter(p + "keytrack"), [this](float value) { tracked = value >= 0.5f; refresh(); }),
	  voicingLink(s, p + "voicing", filled(voicing, *s.getParameter(p + "voicing")))
{
	filled(drums, *s.getParameter(p + instrument::drums::PARAMETER));
	drums.onChange = [this]
	{
		if (drums.getSelectedId() > 0 && drums.getSelectedId() - 1 != drum)
			choose(drums.getSelectedId() - 1);
	};
	hint.setFont(juce::FontOptions(type.regular));
	hint.setColour(juce::Label::textColourId, juce::Colour(palette.mediumGrey));
	hint.setJustificationType(juce::Justification::topLeft);
	hint.setMinimumHorizontalScale(1.0f);
	for (auto *child : std::initializer_list<juce::Component *>{&drums, &voicing, &hint, &keyboard})
		addAndMakeVisible(child);
	drumLink.sendInitialUpdate();
	trackLink.sendInitialUpdate();
}

void DrumEditor::set(const juce::String &suffix, double value)
{
	auto *parameter = state.getParameter(prefix + suffix);
	parameter->beginChangeGesture();
	parameter->setValueNotifyingHost(parameter->convertTo0to1(static_cast<float>(value)));
	parameter->endChangeGesture();
}

void DrumEditor::choose(int id)
{
	using namespace instrument;
	set(drums::PARAMETER, id);
	if (id == DrumFree)
		return;
	set("keytrack", 0.0);
	set("exciter", ExciterStrike);
	set("pos", drums::NEUTRAL);
	set("hardness", drums::NEUTRAL);
	set("release", 0.0);
	if (id == DrumZones)
		return;
	const auto &head = drums::HEADS[id];
	set("material", head.material);
	set("size", head.diameter);
	set("thickness", head.thickness);
	set("tension", head.tension);
	set("loss", head.loss);
	set("tilt", head.tilt);
	set("force", head.force);
	set("pickup", drums::PICKUP);
	set("pitch", 0.0);
}

void DrumEditor::refresh()
{
	drums.setSelectedId(drum + 1, juce::dontSendNotification);
	const bool strokes = drum != instrument::DrumFree && !tracked;
	voicing.setEnabled(!strokes);
	hint.setText(strokes ? "Each key is a stroke, the same in every octave. Both hands share one head: a muted stroke stops it."
				 : drum == instrument::DrumFree ? "The keys play notes on a head tuned to each of them."
												: "Key Track is on: the keys play notes with the drum's open stroke.",
				 juce::dontSendNotification);
	keyboard.setDrum(drum, strokes);
}

void DrumEditor::resized()
{
	auto area = getLocalBounds();
	drums.setBounds(area.removeFromTop(sizes.buttonHeight));
	area.removeFromTop(space.md);
	voicing.setBounds(area.removeFromTop(sizes.buttonHeight));
	area.removeFromTop(space.md);
	hint.setBounds(area.removeFromTop(sizes.drumHint));
	keyboard.setBounds(area);
}
