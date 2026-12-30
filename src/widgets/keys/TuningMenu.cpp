// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/keys/TuningMenu.h"
#include "PluginProcessor.h"
#include "core/modules/ParameterRegistry.h"
#include "core/tuning/TemperamentConstants.hpp"
#include "core/tuning/TuningProfiles.h"

using instrument::TuningLibrary;
using instrument::TuningProfile;

namespace
{
	LibraryPill<TuningProfile>::Source sourceOf(UiContext &ui, int module)
	{
		const juce::String prefix(instrument::ParameterRegistry::modulePrefix(module)), whose(instrument::MODULE_NAMES[module]);
		juce::StringArray knobs{prefix + instrument::temperament::TONIC_ID};
		for (int d = 0; d < instrument::OCTAVE_SEMITONES; ++d)
			knobs.add(prefix + juce::String(instrument::temperament::degreeId(d)));
		const auto &tunings = ui.processor.getTunings();
		return {"tuning", whose, "Scale of " + whose, knobs, tunings.files(), instrument::TuningProfiles::all(),
				[&ui, module] { return TuningLibrary::capture(ui.state, module); },
				[&ui, module](const TuningProfile &scale) { ui.processor.edits().changeSound([&] { TuningLibrary::apply(ui.state, module, scale); }); },
				[&tunings](const juce::String &name, const TuningProfile &scale) { return tunings.save(name, scale); },
				[&tunings](const juce::String &name) { return tunings.read(name); }};
	}
}

TuningMenu::TuningMenu(UiContext &context, int module) : LibraryPill(context, "Scale", sourceOf(context, module)), ui(context) {}

void TuningMenu::addMore(juce::PopupMenu &menu)
{
	menu.addSeparator();
	menu.addItem("Give it to every module", [self = juce::Component::SafePointer<TuningMenu>(this)] { if (self) self->giveToAll(); });
}

void TuningMenu::giveToAll()
{
	const auto scale = getSource().now();
	ui.processor.edits().changeSound([this, &scale]
	{
		for (int m = 0; m < instrument::NUM_MODULES; ++m)
			TuningLibrary::apply(ui.state, m, scale);
	});
}
