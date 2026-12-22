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

DrumEditor::DrumEditor(juce::AudioProcessorValueTreeState &s, const juce::String &p, std::function<unsigned()> strokes)
	: knobs(s, p), range(s, p), delay(s, p), keyboard(std::move(strokes)),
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
	for (auto *child : std::initializer_list<juce::Component *>{&drums, &voicing, &range, &delay, &hint, &keyboard})
		addAndMakeVisible(child);
	drumLink.sendInitialUpdate();
	trackLink.sendInitialUpdate();
}

void DrumEditor::choose(int id)
{
	using namespace instrument;
	knobs.set(drums::PARAMETER, id);
	if (id == DrumFree)
		return;
	knobs.set("keytrack", 0.0);
	knobs.set("exciter", ExciterStrike);
	knobs.set("pos", drums::NEUTRAL);
	knobs.set("hardness", drums::NEUTRAL);
	knobs.set("release", 0.0);
	if (id == DrumZones)
		return;
	const auto &head = drums::HEADS[id];
	knobs.set("material", head.material);
	knobs.set("size", head.diameter);
	knobs.set("thickness", head.thickness);
	knobs.set("tension", head.tension);
	knobs.set("loss", head.loss);
	knobs.set("tilt", head.tilt);
	knobs.set("force", head.force);
	knobs.set("pickup", drums::PICKUP);
	knobs.set("pitch", 0.0);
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
	range.setBounds(area.removeFromTop(sizes.buttonHeight));
	area.removeFromTop(space.md);
	delay.setBounds(area.removeFromTop(sizes.buttonHeight));
	area.removeFromTop(space.md);
	hint.setBounds(area.removeFromTop(sizes.drumHint));
	keyboard.setBounds(area);
}
