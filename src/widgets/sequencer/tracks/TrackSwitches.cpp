// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/sequencer/tracks/TrackSwitches.h"
#include "PluginProcessor.h"
#include "core/modules/ParameterRegistry.h"
#include "core/sequencer/tracks/TrackLaunch.h"
#include "widgets/keys/MidiButtonMenu.h"
#include "widgets/sequencer/tracks/TrackHead.hpp"

TrackSwitches::TrackSwitches(UiContext &context, int m)
	: ui(context), module(m), data(context.processor.getSequencerData()),
	  launch(ui::IconId::play, "Play / stop at the next bar. With Feel, drums lead up to it with what they have just heard. A second click cancels a pending change.", IconButton::Behaviour::momentary, ui::IconId::stop),
	  solo(ui::IconId::headphones, "Solo", IconButton::Behaviour::momentary), mute(ui::IconId::speakerSlash, "Mute", IconButton::Behaviour::momentary),
	  arm(ui::IconId::record, "Armed: Rec writes the keys in this track. With no track armed, in the chosen one.", IconButton::Behaviour::momentary),
	  phrase(ui::IconId::roll, "Open the roll, and choose what plays this track: its steps, held notes, the line of a drone, its own strings", IconButton::Behaviour::momentary)
{
	const juce::String prefix(instrument::ParameterRegistry::modulePrefix(module));
	setName(prefix + "switches");
	const auto add = [&](IconButton &button, const char *name, juce::Colour lit, std::function<void()> click)
	{
		button.setName(prefix + name);
		button.setColour(juce::TextButton::buttonOnColourId, lit);
		button.setColour(juce::TextButton::textColourOnId, juce::Colour(ui::palette().obsidian));
		button.onClick = std::move(click);
		addAndMakeVisible(button);
	};
	auto &track = data.tracks[static_cast<std::size_t>(module)];
	add(launch, "launch", ui::moduleColour(module), [this] { start(); });
	MidiButtonMenu::attach(ui, launch, instrument::midibutton::Launch + module);
	add(solo, "solo", juce::Colour(ui::palette().gold), [this, &track] { turn(track.solo); });
	add(mute, "mute", juce::Colour(ui::palette().warmWhite), [this, &track] { turn(track.mute); });
	add(arm, "arm", juce::Colour(ui::palette().terracotta), [this, &track] { track.armed.store(!track.armed.load()); refresh(); });
	MidiButtonMenu::attach(ui, arm, instrument::midibutton::Arm + module);
	add(phrase, "phrase", ui::moduleColour(module), [this] { if (onPhrase) onPhrase(); });
	ui.frames.add(this);
	refresh();
}

TrackSwitches::~TrackSwitches() { ui.frames.remove(this); }

bool TrackSwitches::rolling() const { return ui.processor.isHostDriven() ? data.hostPlaying.load() : data.isPlaying.load(); }

void TrackSwitches::turn(std::atomic<bool> &on)
{
	ui.processor.edits().beginSequence();
	on.store(!on.load());
	ui.processor.edits().endSequence();
	refresh();
}

void TrackSwitches::start()
{
	const bool itself = ui.modules.of(module).playsItself();
	instrument::TrackLaunch::set(data, module, rolling(), itself, !instrument::TrackLaunch::isOn(data, module, rolling(), itself));
	refresh();
}

void TrackSwitches::refresh()
{
	const auto &track = data.tracks[static_cast<std::size_t>(module)];
	const auto show = [](IconButton &button, bool on)
	{
		if (button.getToggleState() != on)
			button.setToggleState(on, juce::dontSendNotification);
	};
	// Colour always follows the transport request, even when the strings can be auditioned alone.
	show(launch, track.requested.load());
	show(solo, track.solo.load());
	show(mute, track.mute.load());
	show(arm, track.armed.load());
	show(phrase, data.phrases.enabled(data.shown(module)));
	launch.setWaiting(rolling() && track.requested.load() != track.running.load(), ui.beat.lit());
}

void TrackSwitches::frame(double)
{
	if (isShowing())
		refresh();
}

int TrackSwitches::widthFor(int side) { return COUNT * side + (COUNT - 1) * trackHead::BETWEEN; }

void TrackSwitches::resized()
{
	auto row = getLocalBounds();
	const int side = (getWidth() - (COUNT - 1) * trackHead::BETWEEN) / COUNT;
	for (auto *button : {&launch, &solo, &mute, &arm, &phrase})
	{
		button->setBounds(row.removeFromLeft(side).withSizeKeepingCentre(side, side));
		row.removeFromLeft(trackHead::BETWEEN);
	}
}
