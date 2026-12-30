// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/home/HomeSync.h"

HomeSync::HomeSync(instrument::StandaloneSession &session, FrameClock &clock)
	: alone(session), sync(session.sync), frames(clock)
{
	frames.add(this);
	sync.changed = [safe = juce::Component::SafePointer<HomeSync>(this)]
	{
		if (safe != nullptr)
			safe->refresh();
	};
	refresh();
}

HomeSync::~HomeSync()
{
	frames.remove(this);
	sync.changed = {};
}

void HomeSync::frame(double)
{
	if (!alone.link)
		return;
	const bool on = alone.link->enabled();
	const int peers = on ? alone.link->peers() : -1;
	const int bpm = on ? juce::roundToInt(alone.link->tempo() * 10) : 0;
	if (shownPeers == peers && shownTempo == bpm)
		return;
	shownPeers = peers;
	shownTempo = bpm;
	link->setToggleState(on, juce::dontSendNotification);
	startStop->setEnabled(on);
	const auto devices = peers == 0 ? juce::String("Waiting for peers") : juce::String(peers) + (peers == 1 ? " peer" : " peers");
	status->setText(on ? devices + "  /  " + juce::String(bpm / 10.0, 1) + " BPM" : juce::String("Off"), juce::dontSendNotification);
}

void HomeSync::refresh()
{
	clear();
	if (alone.link)
	{
		link = &toggle("Ableton Link", alone.link->enabled(), [this](bool on)
		{
			alone.enableLink(on);
			frame(0.0);
		});
		startStop = &toggle("Start Stop Sync", alone.link->syncTransport(), [this](bool on) { alone.link->syncTransport(on); });
		startStop->setTooltip("Share future Play and Stop commands with participants using Start Stop Sync.");
		auto label = std::make_unique<juce::Label>();
		status = label.get();
		status->setName("Link session");
		place("Link session", std::move(label));
		shownPeers = -2;
		frame(0.0);
	}
	line("MIDI clock", "Transport tempo while playing (24 pulses per quarter note)");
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
	say("Link shares tempo and phase over the local network. Start Stop Sync also shares Play and Stop. "
		"Set MIDI receivers to external clock. Send transport adds MIDI Start, Continue and Stop. Selected ports reconnect automatically.");
	resized();
	repaint();
}
