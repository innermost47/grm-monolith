// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/room/RoomKeyLayoutMenu.h"
#include "PluginProcessor.h"
#include "core/modules/ParameterRegistry.h"
#include "core/room/keys/RoomKeyLayouts.h"
#include "widgets/room/RoomKeyLayoutLine.h"

using instrument::RoomKeyLayout;
using instrument::RoomKeyLibrary;

namespace
{
	LibraryPill<RoomKeyLayout>::Source sourceOf(UiContext &ui)
	{
		juce::StringArray knobs{instrument::ROOM_KEY_PHASE_ID, instrument::ROOM_KEY_DEPTH_ID};
		for (int m = 0; m < instrument::NUM_MODULES; ++m)
			for (const auto &suffix : instrument::roomkeys::suffixes())
				knobs.add(juce::String(instrument::ParameterRegistry::modulePrefix(m) + suffix));
		const auto &layouts = ui.processor.getKeyLayouts();
		return {"layout", "the keyboard", "How the keys move the four modules", knobs, layouts.files(), instrument::RoomKeyLayouts::all(),
				[&ui] { return RoomKeyLibrary::capture(ui.state); },
				[&ui](const RoomKeyLayout &layout) { ui.processor.edits().changeSound([&] { RoomKeyLibrary::apply(ui.state, layout); }); },
				[&layouts](const juce::String &name, const RoomKeyLayout &layout) { return layouts.save(name, layout); },
				[&layouts](const juce::String &name) { return layouts.read(name); }};
	}
}

RoomKeyLayoutMenu::RoomKeyLayoutMenu(UiContext &context) : LibraryPill(context, "Key layout", sourceOf(context)) {}

void RoomKeyLayoutMenu::dress(juce::PopupMenu::Item &line, const RoomKeyLayout &layout) const { line.customComponent = new RoomKeyLayoutLine(layout, line.isTicked); }
