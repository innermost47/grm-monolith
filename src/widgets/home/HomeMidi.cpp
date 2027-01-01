// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/home/HomeMidi.h"
#include "widgets/keys/ComputerKeysPill.h"
#include "widgets/shell/Deletion.h"
#include "widgets/keys/LastKeyLabel.h"
#include "widgets/keys/MidiRouteChoice.h"
#include "PluginProcessor.h"

HomeMidi::HomeMidi(UiContext &context, std::function<void()> showMapping) : ui(context), mapping(std::move(showMapping)), processor(context.processor)
{
	if (processor.standalone() != nullptr)
		plugged = juce::MidiDeviceListConnection::make([this] { refresh(); });
	refresh();
}

// A refresh removes the button that has just been clicked: it lets it finish first.
void HomeMidi::refreshLater()
{
	const juce::Component::SafePointer<HomeMidi> safe(this);
	juce::MessageManager::callAsync([safe]
	{
		if (safe != nullptr)
			safe->refresh();
	});
}

void HomeMidi::forgetAll()
{
	Deletion::ask(ui, *this, "Forget the learned controls", juce::String("Forget what every controller moves, and what every pad presses?") + Deletion::UNDO, [this]
	{
		processor.getMidiLearnManager().clearAll();
		processor.edits().captureMappings();
		refreshLater();
	}, "Forget");
}

void HomeMidi::refresh()
{
	clear();
	auto &learned = processor.getMidiLearnManager();
	const int count = learned.linkedCount(), pads = learned.buttons().count();
	const auto counted = [](int many, const char *what) { return many == 0 ? juce::String() : juce::String(many) + " " + what + (many == 1 ? "" : "s"); };
	juce::StringArray said{counted(count, "knob"), counted(pads, "button")};
	said.removeEmptyStrings();
	line("Learned controls", said.isEmpty() ? juce::String("None yet. A right-click on a knob or a button, then a move of a controller or a hit on a pad, links the two.") : said.joinIntoString(", "));
	button("Show them", mapping).setTooltip("Every link, its range and its way, and how the pads are lit");
	if (!said.isEmpty())
		button("Forget them all", [this] { forgetAll(); });
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
		place(juce::String(instrument::MODULE_NAMES[m]) + " is played by", std::make_unique<MidiRouteChoice>(ui, m));
	place("Last key", std::make_unique<LastKeyLabel>(ui));
	if (processor.standalone() == nullptr)
		say("Each module answers the tracks of the DAW that play on its channel.");
	if (auto *alone = processor.standalone())
	{
		place(instrument::ComputerKeys::device().name, std::make_unique<ComputerKeysPill>(ui));
		const auto inputs = juce::MidiInput::getAvailableDevices();
		for (const auto &input : inputs)
			toggle(input.name, alone->devices.isMidiInputDeviceEnabled(input.identifier), [&devices = alone->devices, id = input.identifier](bool on) { devices.setMidiInputDeviceEnabled(id, on); });
		if (inputs.isEmpty())
			say("No MIDI device is plugged in. One that comes later shows here at once.");
	}
	resized();
	repaint();
}
