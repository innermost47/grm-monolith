// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/rolls/NoteTools.h"
#include "core/gestures/GestureTargets.h"
#include "core/rolls/NoteTraits.h"
#include "models/window/ChoiceIconSet.hpp"
#include "style/IconLibrary.h"

using instrument::GestureTargets;
using instrument::NOTE_LANE;

namespace
{
	constexpr int ICON = 18, NUMBER = 52, GAP = 4, BETWEEN = 8;
	constexpr float STEP = 0.05f; // of the travel of a knob, or of a velocity, each time it is pulled by one
	constexpr double SEMITONE = 1.0;
	const instrument::ControlView VELOCITY{"Velocity", "velocity", true};

	float stepOf(int lane) { return lane == instrument::LfoPitch ? GestureTargets::travel(lane, static_cast<float>(SEMITONE)) - GestureTargets::travel(lane, 0.0f) : STEP; }
}

NoteTools::NoteTools(TrackKnobs &trackKnobs, PhraseSheet &shared, PhraseRoll &notes) : knobs(trackKnobs), sheet(shared), roll(notes)
{
	setName("Note tools");
	const auto add = [this](int lane, const juce::String &name)
	{
		Tool tool;
		tool.lane = lane;
		tool.number = std::make_unique<NumberDrag>(name);
		tool.number->setName(name);
		addAndMakeVisible(*tool.number);
		tools.push_back(std::move(tool));
	};
	add(NOTE_LANE, "Note velocity");
	for (const int target : instrument::NoteTraits::SHOWN)
		add(target, "Note knob " + juce::String(target));
	for (auto &tool : tools)
	{
		tool.number->onPull = [this, &tool](int by, bool done) { pull(tool, by, done); };
		tool.number->onType = [this, &tool](const juce::String &text) { type(tool, text); };
	}
	setVisible(false);
}

void NoteTools::setTrack(int)
{
	for (auto &tool : tools)
	{
		tool.control = tool.lane == NOTE_LANE ? VELOCITY : knobs.control(tool.lane);
		tool.number->setVisible(tool.control.heard);
		tool.number->setTooltip(juce::String(tool.control.label) + (tool.lane == NOTE_LANE ? " of these notes" : " while these notes last: its curve is written there") + ". Pulled up or down, or typed after a double-click.");
	}
	resized();
	repaint();
}

float NoteTools::valueOf(int lane) const
{
	const auto &note = roll.chosen().front();
	return lane == NOTE_LANE ? note.velocity : instrument::NoteTraits::travel(sheet.drawn(), note, sheet.getVoice(), lane);
}

void NoteTools::refresh()
{
	const bool wanted = !roll.chosen().empty();
	bool changed = wanted != isVisible();
	if (wanted)
		for (auto &tool : tools)
		{
			if (tool.lane != NOTE_LANE && tool.control.heard != sheet.getVoice().rest[static_cast<std::size_t>(tool.lane)].has_value())
			{
				setTrack(0); // the instrument is another one
				changed = true;
			}
			const float value = valueOf(tool.lane);
			tool.number->show(tool.lane == NOTE_LANE ? juce::String(juce::roundToInt(100.0f * value)) + " %" : knobs.valueText(tool.lane, value));
			tool.number->setEnabled(!sheet.isLocked(tool.lane));
			tool.number->setAlpha(tool.number->isEnabled() ? 1.0f : 0.5f);
		}
	setVisible(wanted);
	if (changed && onAppear)
		onAppear();
}

void NoteTools::pull(const Tool &tool, int by, bool done)
{
	if (!roll.chosen().empty() && tool.number->isEnabled())
		roll.shapeChosen(tool.lane, static_cast<float>(by) * stepOf(tool.lane), rest(tool.lane), done);
}

void NoteTools::type(const Tool &tool, const juce::String &text)
{
	if (roll.chosen().empty() || !tool.number->isEnabled() || !text.containsAnyOf("0123456789"))
		return;
	const float typed = text.replaceCharacter(',', '.').retainCharacters("0123456789.-").getFloatValue();
	const float wanted = tool.lane == NOTE_LANE ? typed / 100.0f : GestureTargets::travel(tool.lane, typed);
	roll.shapeChosen(tool.lane, juce::jlimit(0.0f, 1.0f, wanted) - valueOf(tool.lane), rest(tool.lane), true);
}

int NoteTools::width() const
{
	const auto shown = std::count_if(tools.begin(), tools.end(), [](const Tool &t) { return t.control.heard; });
	return static_cast<int>(shown) * (ICON + GAP + NUMBER + BETWEEN);
}

void NoteTools::resized()
{
	auto area = getLocalBounds();
	for (auto &tool : tools)
		if (tool.control.heard)
		{
			tool.icon = area.removeFromLeft(ICON).withSizeKeepingCentre(ICON, ICON).toFloat();
			area.removeFromLeft(GAP);
			tool.number->setBounds(area.removeFromLeft(NUMBER));
			area.removeFromLeft(BETWEEN);
		}
}

void NoteTools::paint(juce::Graphics &g)
{
	for (const auto &tool : tools)
		if (tool.control.heard)
			IconLibrary::getInstance().draw(g, ui::targetIcon(tool.control.meaning), tool.icon, juce::Colour(ui::palette().warmWhite).withAlpha(0.8f));
}
