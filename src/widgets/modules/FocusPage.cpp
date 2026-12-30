// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/modules/FocusPage.h"
#include "widgets/modules/ModuleFace.h"

FocusPage::FocusPage(UiContext &context) : ui(context), tabs(context)
{
	setName("Focus");
	addAndMakeVisible(tabs);
	tabs.onChoose = [this](int module) { show(module); };
	show(ui.view.module.load());
}

std::unique_ptr<juce::Component> FocusPage::makeFace(UiContext &context, int module) { return std::make_unique<ModuleFace>(context, module); }

void FocusPage::show(int module)
{
	face = makeFace(ui, module);
	addAndMakeVisible(*face);
	tabs.toFront(false);
	resized();
}

void FocusPage::resized()
{
	tabs.setBounds(9, 12, 422, ModuleTabs::HEIGHT);
	if (face)
		face->setBounds(getLocalBounds());
}
