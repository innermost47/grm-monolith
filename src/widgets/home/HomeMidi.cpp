// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "HomeMidi.h"
#include "../../PluginProcessor.h"

HomeMidi::HomeMidi(GrmMonolithAudioProcessor &p) : processor(p)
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

void HomeMidi::refresh()
{
	clear();
	auto &learned = processor.getMidiLearnManager();
	int count = 0;
	for (int i = 0; i < learned.count(); ++i)
		count += learned.getMappedCC(i) >= 0;
	line("Learned controls", count == 0 ? juce::String("None yet. Right-click a knob, then move a controller.") : juce::String(count) + (count == 1 ? " knob" : " knobs"));
	if (count > 0)
		button("Forget them all", [this]
		{
			processor.getMidiLearnManager().clearAll();
			processor.edits().captureMappings();
			refreshLater();
		});
	if (auto *alone = processor.standalone())
	{
		const auto inputs = juce::MidiInput::getAvailableDevices();
		for (const auto &input : inputs)
			toggle(input.name, alone->devices.isMidiInputDeviceEnabled(input.identifier), [&devices = alone->devices, id = input.identifier](bool on) { devices.setMidiInputDeviceEnabled(id, on); });
		if (inputs.isEmpty())
			say("No MIDI device is plugged in. One that comes later shows here at once.");
	}
	resized();
	repaint();
}
