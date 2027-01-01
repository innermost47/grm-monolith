// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/keys/tuning/TuningMenu.h"
#include "PluginProcessor.h"
#include "core/modules/ParameterRegistry.h"
#include "core/tuning/TemperamentConstants.hpp"
#include "core/tuning/SharedTuning.h"
#include "core/tuning/TuningProfiles.h"

using instrument::TuningLibrary;
using instrument::TuningProfile;

namespace
{
	void give(UiContext &ui, int module, const TuningProfile &scale)
	{
		ui.processor.edits().changeSound([&]
		{
			for (int m = 0; m < instrument::NUM_MODULES; ++m)
				if (module == TuningMenu::EVERY || m == module)
					TuningLibrary::apply(ui.state, m, scale);
		});
	}

	LibraryPill<TuningProfile>::Source sourceOf(UiContext &ui, int module)
	{
		const bool every = module == TuningMenu::EVERY;
		const juce::String whose(every ? "every module" : instrument::MODULE_NAMES[module]);
		juce::StringArray knobs;
		for (int m = 0; m < instrument::NUM_MODULES; ++m)
			if (every || m == module)
			{
				const juce::String prefix(instrument::ParameterRegistry::modulePrefix(m));
				knobs.add(prefix + instrument::temperament::TONIC_ID);
				for (int d = 0; d < instrument::OCTAVE_SEMITONES; ++d)
					knobs.add(prefix + juce::String(instrument::temperament::degreeId(d)));
			}
		const auto &tunings = ui.processor.getTunings();
		return {"tuning", whose, "Scale of " + whose, knobs, tunings.files(), instrument::TuningProfiles::all(),
				[&ui, module, every] { return TuningLibrary::capture(ui.state, every ? ui.view.module.load() : module); },
				[&ui, module](const TuningProfile &scale) { give(ui, module, scale); },
				[&tunings](const juce::String &name, const TuningProfile &scale) { return tunings.save(name, scale); },
				[&tunings](const juce::String &name) { return tunings.read(name); }};
	}
}

TuningMenu::TuningMenu(UiContext &context, int whose) : LibraryPill(context, whose == EVERY ? "Every scale" : "Scale", sourceOf(context, whose)), ui(context), module(whose) {}

const TuningProfile *TuningMenu::known() const { return module == EVERY && !instrument::SharedTuning(ui.state).sameScale() ? nullptr : LibraryPill::known(); }

juce::String TuningMenu::unnamed() const { return module == EVERY && !instrument::SharedTuning(ui.state).sameScale() ? "Mixed" : "Edited"; }

void TuningMenu::addMore(juce::PopupMenu &menu)
{
	if (module == EVERY)
		return;
	menu.addSeparator();
	menu.addItem("Give it to every module", [self = juce::Component::SafePointer<TuningMenu>(this)] { if (self) self->giveToAll(); });
}

void TuningMenu::giveToAll() { give(ui, EVERY, getSource().now()); }
