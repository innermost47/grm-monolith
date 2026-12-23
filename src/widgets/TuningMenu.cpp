// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "TuningMenu.h"
#include <algorithm>
#include "../PluginProcessor.h"
#include "../core/ParameterRegistry.h"
#include "../core/TuningProfiles.h"
#include "../style/MenuPlace.h"

using instrument::TuningLibrary;
using instrument::TuningProfile;

TuningMenu::TuningMenu(UiContext &context, int m)
	: MenuPill("Scale"), ui(context), module(m), files(context, *this, context.processor.getTunings().files(), "tuning", instrument::MODULE_NAMES[m])
{
	const auto &tunings = ui.processor.getTunings();
	files.onSave = [this, &tunings](const juce::String &name) { return tunings.save(name, TuningLibrary::capture(ui.state, module)); };
	files.onTake = [this, &tunings](const juce::String &name) { return take(tunings.read(name)); };
	files.onChange = [this] { readMine(); };
	onClick = [this] { menu().showMenuAsync(ui::menuOptions(*this)); };
	readMine();
	ui.frames.add(this);
}

TuningMenu::~TuningMenu() { ui.frames.remove(this); }

void TuningMenu::readMine()
{
	const auto &tunings = ui.processor.getTunings();
	mine.clear();
	for (const auto &name : tunings.files().names())
		if (auto scale = tunings.read(name))
			mine.push_back(std::move(*scale));
	shown.reset();
	frame(0.0);
}

const TuningProfile *TuningMenu::known(const TuningProfile &scale) const
{
	for (const auto *list : {&instrument::TuningProfiles::all(), &mine})
		if (const auto found = std::find_if(list->begin(), list->end(), [&](const auto &p) { return p.sameScale(scale); }); found != list->end())
			return &*found;
	return nullptr;
}

void TuningMenu::frame(double)
{
	const auto now = TuningLibrary::capture(ui.state, module);
	if (shown && shown->sameScale(now))
		return;
	shown = now;
	const auto *profile = known(now);
	setChoice(profile != nullptr ? juce::String(profile->shortName) : juce::String("Edited"));
	setTooltip("Scale of " + juce::String(instrument::MODULE_NAMES[module]) + ": " + (profile != nullptr ? juce::String(profile->name) : juce::String("set by hand")));
}

juce::PopupMenu TuningMenu::menu()
{
	juce::PopupMenu all;
	files.addTo(all);
	const juce::Component::SafePointer<TuningMenu> self(this);
	const auto *current = known(TuningLibrary::capture(ui.state, module));
	std::string family;
	for (const auto &profile : instrument::TuningProfiles::all())
	{
		if (std::exchange(family, profile.family) != profile.family)
			all.addSectionHeader(juce::String(family));
		all.addItem(juce::String(profile.name), true, &profile == current, [self, &profile] { if (self) self->take(profile); });
	}
	all.addSeparator();
	all.addItem("Give it to every module", [self] { if (self) self->giveToAll(); });
	return all;
}

bool TuningMenu::take(const std::optional<TuningProfile> &scale)
{
	if (scale)
		ui.processor.edits().changeSound([this, &scale] { TuningLibrary::apply(ui.state, module, *scale); });
	return scale.has_value();
}

void TuningMenu::giveToAll()
{
	const auto scale = TuningLibrary::capture(ui.state, module);
	ui.processor.edits().changeSound([this, &scale]
	{
		for (int m = 0; m < instrument::NUM_MODULES; ++m)
			TuningLibrary::apply(ui.state, m, scale);
	});
}
