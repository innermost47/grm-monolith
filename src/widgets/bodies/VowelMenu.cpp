// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/bodies/VowelMenu.h"
#include "PluginProcessor.h"
#include "core/gestures/KnobWriter.h"
#include "core/modules/ParameterRegistry.h"
#include "core/winds/MouthConstants.hpp"
#include "style/MenuPlace.h"

using instrument::Vowels;
namespace mouth = instrument::mouth;

VowelMenu::VowelMenu(UiContext &context, int module)
	: ui(context), prefix(instrument::ParameterRegistry::modulePrefix(module)), pill(prefix + "vowel")
{
	setName(pill.getName());
	pill.onClick = [this] { open(); };
	addAndMakeVisible(pill);
	for (const auto &organ : mouth::ORGANS)
		ui.state.addParameterListener(prefix + organ.id, this);
	refresh();
}

VowelMenu::~VowelMenu()
{
	cancelPendingUpdate();
	for (const auto &organ : mouth::ORGANS)
		ui.state.removeParameterListener(prefix + organ.id, this);
}

int VowelMenu::getChoice() const
{
	instrument::MouthGesture now;
	for (int t = instrument::LfoJaw; t < instrument::LfoJaw + mouth::COUNT; ++t)
		*now.organ(t) = ui.state.getRawParameterValue(prefix + mouth::of(t).id)->load();
	return Vowels::of(now);
}

void VowelMenu::choose(int vowel)
{
	auto gesture = Vowels::all()[static_cast<std::size_t>(vowel)].gesture;
	const instrument::KnobWriter knobs(ui.state, prefix, &ui.processor.knobRests());
	ui.processor.edits().changeSound([&]
	{
		for (int t = instrument::LfoJaw; t < instrument::LfoJaw + mouth::COUNT; ++t)
			knobs.set(mouth::of(t).id, *gesture.organ(t));
	});
	refresh();
}

void VowelMenu::refresh()
{
	const int now = getChoice();
	pill.setChoice(now == Vowels::NONE ? "As the organs stand" : Vowels::all()[static_cast<std::size_t>(now)].name);
}

void VowelMenu::open()
{
	juce::PopupMenu menu;
	for (int i = 0; i < Vowels::COUNT; ++i)
		menu.addItem(i + 1, Vowels::all()[static_cast<std::size_t>(i)].name, true, i == getChoice());
	menu.showMenuAsync(ui::choiceOptions(pill, menu), [self = juce::Component::SafePointer<VowelMenu>(this)](int result)
	{
		if (self != nullptr && result > 0)
			self->choose(result - 1);
	});
}
