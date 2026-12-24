// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "MaterialMenu.h"
#include "../core/StringSetConstants.hpp"

using namespace instrument;

MaterialMenu::MaterialMenu(UiContext &context, int module)
	: ui(context), prefix(ParameterRegistry::modulePrefix(module)), body(context, prefix + "material", ui::moduleColour(module)), strings(context, module, courses::MATTER_ID)
{
	strings.getPill().setTooltip("What every string is made of. As built, each has its own. Otherwise they are all of this matter, as tight and as heavy as they were.");
	// Before the strings had a matter of their own, a sound said it with the material of its module.
	strings.lineOf = [this](int choice)
	{
		const auto read = [this](const char *suffix) { return juce::roundToInt(ui.state.getRawParameterValue(prefix + suffix)->load()); };
		return courses::matterOf(static_cast<StringSet>(read("string_set")), choice, read("material")) + 1;
	};
	addAndMakeVisible(body);
	addChildComponent(strings);
}

void MaterialMenu::refresh(const ModuleControlWatcher &watcher)
{
	const bool strung = watcher.hasStringOptions() && !watcher.isPiano() && watcher.stringSet() != GenericStrings;
	body.setVisible(!strung);
	strings.setVisible(strung);
	body.setEnabled(watcher.view("material").heard);
	strings.refresh();
}

void MaterialMenu::resized()
{
	body.setBounds(getLocalBounds());
	strings.setBounds(getLocalBounds());
}
