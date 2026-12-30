// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <juce_audio_devices/juce_audio_devices.h>
#include <atomic>

namespace instrument
{
	// The project authorises a particular input and output path. Never look up a device on the audio thread.
	class InputMonitor final : private juce::ChangeListener
	{
	public:
		~InputMonitor() override
		{
			if (devices)
				devices->removeChangeListener(this);
		}

		void attach(juce::AudioDeviceManager &manager)
		{
			devices = &manager;
			devices->addChangeListener(this);
			refresh();
		}

		// Invalidate the previous route synchronously, before any samples from the new driver arrive.
		void suspend() { ++generation; }
		bool enabled() const { return authorised.load() == generation.load(); }
		bool available() const { return !current.isEmpty() && seen == generation.load(); }
		bool pending() const { return requested.isNotEmpty() && !enabled(); }

		void choose(bool on)
		{
			if (on && !available())
				return;
			requested = on ? current : juce::String();
			apply();
		}

		void write(juce::XmlElement &xml) const
		{
			if (requested.isNotEmpty())
				xml.setAttribute(KEY, requested);
		}

		juce::String beginRestore(juce::XmlElement &xml)
		{
			choose(false);
			const auto route = xml.getStringAttribute(KEY);
			xml.removeAttribute(KEY);
			return route;
		}

		void restore(const juce::String &route)
		{
			requested = route;
			apply();
		}

		unsigned revision() const { return generation.load(); }

		void connected(const juce::String &path, unsigned revision)
		{
			current = path;
			seen = revision;
			apply();
		}

	private:
		void apply() { authorised.store(current.isNotEmpty() && requested == current ? seen : 0); }
		void changeListenerCallback(juce::ChangeBroadcaster *) override { refresh(); }

		void refresh()
		{
			const unsigned before = revision();
			auto *device = devices->getCurrentAudioDevice();
			if (!device || !device->isOpen() || !device->isPlaying() || device->getActiveInputChannels().isZero() || device->getActiveOutputChannels().isZero())
				return connected({}, before);
			const auto setup = devices->getAudioDeviceSetup();
			juce::String path;
			const auto append = [&](const juce::String &name) { path << name.length() << ":" << name; };
			append(device->getTypeName());
			append(device->getName());
			append(setup.inputDeviceName);
			append(setup.outputDeviceName);
			for (bool input : {true, false})
			{
				const auto mask = input ? device->getActiveInputChannels() : device->getActiveOutputChannels();
				const auto names = input ? device->getInputChannelNames() : device->getOutputChannelNames();
				append(mask.toString(16));
				for (int i = mask.findNextSetBit(0); i >= 0; i = mask.findNextSetBit(i + 1))
					append(names[i]);
			}
			connected(path, before);
		}

		static constexpr const char *KEY = "monitoredAudioRoute";
		juce::AudioDeviceManager *devices = nullptr;
		juce::String current, requested;
		unsigned seen = 0;
		std::atomic<unsigned> generation{1}, authorised{0};
	};
}
