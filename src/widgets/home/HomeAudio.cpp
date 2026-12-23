// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "HomeAudio.h"

namespace
{
	juce::String rateName(double rate) { return juce::String(juce::roundToInt(rate)) + " Hz"; }
	juce::String bufferName(int samples, double rate)
	{
		return juce::String(samples) + " samples" + (rate > 0.0 ? ", " + juce::String(1000.0 * samples / rate, 1) + " ms" : juce::String());
	}
	// "1 and 2", with the names the device gives them.
	juce::String pairName(const juce::StringArray &channels, int first)
	{
		const juce::String numbers = juce::String(first + 1) + (first + 1 < channels.size() ? " and " + juce::String(first + 2) : juce::String());
		return channels[first].isEmpty() ? numbers : numbers + "  (" + channels[first] + ")";
	}
}

HomeAudio::HomeAudio(juce::AudioDeviceManager &managed) : devices(managed)
{
	devices.addChangeListener(this);
	refresh();
}

HomeAudio::~HomeAudio() { devices.removeChangeListener(this); }

void HomeAudio::change(const std::function<void(juce::AudioDeviceManager::AudioDeviceSetup &)> &edit)
{
	auto setup = devices.getAudioDeviceSetup();
	edit(setup);
	trouble = devices.setAudioDeviceSetup(setup, true);
	refresh();
}

void HomeAudio::refresh()
{
	using Setup = juce::AudioDeviceManager::AudioDeviceSetup;
	clear();
	auto *type = devices.getCurrentDeviceTypeObject();
	auto *device = devices.getCurrentAudioDevice();
	const auto setup = devices.getAudioDeviceSetup();
	menu("Audio system", type != nullptr ? type->getTypeName() : juce::String("None"), [this](juce::PopupMenu &list)
	{
		for (auto *known : devices.getAvailableDeviceTypes())
			list.addItem(known->getTypeName(), true, known->getTypeName() == devices.getCurrentAudioDeviceType(), [this, name = known->getTypeName()]
			{
				trouble.clear();
				devices.setCurrentAudioDeviceType(name, true);
				refresh();
			});
	});
	menu("Device", setup.outputDeviceName.isNotEmpty() ? setup.outputDeviceName : juce::String("None"), [this, setup](juce::PopupMenu &list)
	{
		if (auto *system = devices.getCurrentDeviceTypeObject())
		{
			system->scanForDevices();
			for (const auto &name : system->getDeviceNames(false))
				list.addItem(name, true, name == setup.outputDeviceName, [this, name]
				{
					change([&name](Setup &s)
					{
						s.outputDeviceName = name;
						s.useDefaultOutputChannels = true;
						s.sampleRate = 0.0; // the ones the device is used to
						s.bufferSize = 0;
					});
				});
		}
	});
	if (device != nullptr)
	{
		const auto channels = device->getOutputChannelNames();
		menu("Outputs", pairName(channels, juce::jmax(0, device->getActiveOutputChannels().findNextSetBit(0))), [this, channels, device](juce::PopupMenu &list)
		{
			const int now = device->getActiveOutputChannels().findNextSetBit(0);
			for (int first = 0; first < channels.size(); first += 2)
				list.addItem(pairName(channels, first), true, first == now, [this, first]
				{
					change([first](Setup &s)
					{
						s.useDefaultOutputChannels = false;
						s.outputChannels.clear();
						s.outputChannels.setRange(first, 2, true);
					});
				});
		});
		const double rate = device->getCurrentSampleRate();
		menu("Sample rate", rateName(rate), [this, device, rate](juce::PopupMenu &list)
		{
			for (const double known : device->getAvailableSampleRates())
				list.addItem(rateName(known), true, known == rate, [this, known] { change([known](Setup &s) { s.sampleRate = known; }); });
		});
		menu("Buffer", bufferName(device->getCurrentBufferSizeSamples(), rate), [this, device, rate](juce::PopupMenu &list)
		{
			for (const int samples : device->getAvailableBufferSizes())
				list.addItem(bufferName(samples, rate), true, samples == device->getCurrentBufferSizeSamples(), [this, samples] { change([samples](Setup &s) { s.bufferSize = samples; }); });
		});
		line("Output latency", juce::String(1000.0 * device->getOutputLatencyInSamples() / juce::jmax(1.0, rate), 1) + " ms");
		button("Test sound", [this] { devices.playTestSound(); });
		if (device->hasControlPanel())
			button("Its own panel", [this, device]
			{
				if (device->showControlPanel()) // it changed something: the device has to be opened again
				{
					devices.closeAudioDevice();
					devices.restartLastAudioDevice();
				}
			});
	}
	say(trouble.isNotEmpty() ? trouble : device == nullptr ? juce::String("No sound can be heard: no device is open.") : juce::String());
	resized();
}
