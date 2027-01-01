// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/mapping/MappingMenu.h"
#include "PluginProcessor.h"

using instrument::MappingLibrary;
using instrument::MappingProfile;

namespace
{
	LibraryPill<MappingProfile>::Source sourceOf(UiContext &ui)
	{
		static const std::vector<MappingProfile> none;
		const auto &mappings = ui.processor.getMappings();
		return {"mapping", "the controllers", "What the controllers move", {}, mappings.files(), none,
				[&ui] { return MappingLibrary::capture(ui.processor.getMidiLearnManager()); },
				[&ui](const MappingProfile &mapping)
				{
					auto &edits = ui.processor.edits();
					edits.captureMappings();
					MappingLibrary::apply(ui.processor.getMidiLearnManager(), mapping);
					edits.captureMappings();
				},
				[&mappings](const juce::String &name, const MappingProfile &mapping) { return mappings.save(name, mapping); },
				[&mappings](const juce::String &name) { return mappings.read(name); }};
	}
}

MappingMenu::MappingMenu(UiContext &context) : LibraryPill(context, "Mapping", sourceOf(context)), ui(context) {}

bool MappingMenu::changed()
{
	auto now = ui.processor.getMidiLearnManager().table();
	const bool other = !(now == seen);
	seen = std::move(now);
	return other;
}

void MappingMenu::addMore(juce::PopupMenu &menu)
{
	const auto *now = known();
	const auto name = now != nullptr ? juce::String(now->name) : juce::String();
	auto &kept = ui.processor.preferences();
	const auto first = kept.firstMapping();
	menu.addSeparator();
	menu.addItem("New projects start with " + (name.isEmpty() ? juce::String("this one, once it is saved") : name), name.isNotEmpty(), name.isNotEmpty() && name == first, [&kept, name, first] { kept.setFirstMapping(name == first ? juce::String() : name); });
	if (first.isNotEmpty() && first != name)
		menu.addItem("New projects start with nothing, rather than " + first, [&kept] { kept.setFirstMapping({}); });
}
