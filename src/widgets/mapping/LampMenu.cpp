// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/mapping/LampMenu.h"
#include "PluginProcessor.h"

using instrument::PadLamp;
using instrument::PadLampLibrary;
using instrument::PadLampProfile;

namespace
{
	LibraryPill<PadLampProfile>::Source sourceOf(UiContext &ui, const juce::String &device, std::function<void(const PadLamp &)> give)
	{
		const auto &lamps = ui.processor.getPadLamps();
		return {"pad light", device, "How the pads of " + device + " are lit", {}, lamps.files(), PadLampLibrary::all(),
				[&ui, device] { return PadLampProfile{{}, {}, {}, ui.processor.standalone()->lights.lampOf(device), {}}; },
				[give = std::move(give)](const PadLampProfile &lamp) { give(lamp.lamp); },
				[&lamps](const juce::String &name, const PadLampProfile &lamp) { return lamps.save(name, lamp); },
				[&lamps](const juce::String &name) { return lamps.read(name); }};
	}
}

LampMenu::LampMenu(UiContext &context, const juce::String &device, std::function<void(const PadLamp &)> give) : LibraryPill(context, "Pad lights of " + device, sourceOf(context, device, std::move(give))) {}

bool LampMenu::changed()
{
	const auto now = getSource().now().lamp;
	return std::exchange(seen, now) != now;
}
