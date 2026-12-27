// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "HomeSync.h"

HomeSync::HomeSync(instrument::MidiSync &clock) : sync(clock)
{
	sync.changed = [safe = juce::Component::SafePointer<HomeSync>(this)]
	{
		if (safe != nullptr)
			safe->refresh();
	};
	refresh();
}

HomeSync::~HomeSync() { sync.changed = {}; }

void HomeSync::refresh()
{
	clear();
	line("Clock source", "Monolith tempo while playing (24 pulses per quarter note)");
	auto devices = sync.available();
	for (const auto &device : sync.selected())
		devices.addIfNotAlreadyThere(device);
	juce::StringArray active, offline, busy;
	for (const auto &port : sync.selected())
		(sync.connected(port) ? active : sync.available().contains(port) ? busy : offline).add(port.name);
	menu("MIDI outputs", active.isEmpty() ? "Select outputs" : active.joinIntoString(", "), [safe = juce::Component::SafePointer<HomeSync>(this), devices](juce::PopupMenu &list)
	{
		if (safe == nullptr)
			return;
		if (devices.isEmpty())
			list.addItem(1, "No MIDI outputs detected", false);
		for (const auto &device : devices)
		{
			auto name = device.name;
			if (std::count_if(devices.begin(), devices.end(), [&](const auto &item) { return item.name == device.name; }) > 1)
				name += " (" + device.id + ")";
			if (!safe->sync.available().contains(device))
				name += " (offline)";
			list.addItem(name, true, safe->sync.selected(device), [safe, device]
			{
				if (safe != nullptr)
					safe->sync.select(device);
			});
		}
	});
	toggle("Send transport", sync.transport(), [this](bool on) { sync.transport(on); });
	line("Connected", active.isEmpty() ? "None" : active.joinIntoString(", "));
	if (!offline.isEmpty())
		line("Waiting for", offline.joinIntoString(", "));
	if (!busy.isEmpty())
		line("Could not open", busy.joinIntoString(", "));
	line("Detected outputs", juce::String(sync.available().size()));
	button("Rescan", [safe = juce::Component::SafePointer<HomeSync>(this)]
	{
		juce::MessageManager::callAsync([safe] { if (safe != nullptr) safe->sync.scan(); });
	});
	say("Select a hardware or virtual MIDI output and set the receiving instrument to external MIDI clock. Send transport adds Start, Continue and Stop. Selected ports reconnect automatically.");
	resized();
	repaint();
}
