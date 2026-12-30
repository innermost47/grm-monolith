// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/modules/InstrumentName.h"
#include "PluginProcessor.h"
#include "core/modules/ParameterRegistry.h"

InstrumentName::InstrumentName(UiContext &context, int m) : ui(context), module(m)
{
	const auto &p = ui::palette();
	setFont(juce::FontOptions(ui::Typography{}.regular));
	setMinimumHorizontalScale(0.75f);
	setBorderSize({});
	setInk(juce::Colour(p.warmWhite));
	setColour(textWhenEditingColourId, juce::Colour(p.warmWhite));
	setColour(backgroundWhenEditingColourId, juce::Colour(p.obsidian));
	setModule(m);
	ui.frames.add(this);
}

InstrumentName::~InstrumentName() { ui.frames.remove(this); }

void InstrumentName::setModule(int newModule)
{
	hideEditor(true);
	module = newModule;
	setName(juce::String(instrument::ParameterRegistry::modulePrefix(module)) + "instrument");
	setColour(outlineWhenEditingColourId, ui::moduleColour(module));
	refresh();
}

void InstrumentName::frame(double)
{
	if (shown != ui.modules.version() && !isBeingEdited())
		refresh();
}

void InstrumentName::refresh()
{
	shown = ui.modules.version();
	const auto name = ui.modules.nameOf(module);
	const bool sounds = !ui.modules.of(module).bodyOff();
	setText(name, juce::dontSendNotification);
	setEditable(false, sounds);
	setTooltip(sounds ? name + ". A double-click gives it another name; left empty, it takes its own back." : juce::String());
}

void InstrumentName::edit()
{
	if (isEditableOnDoubleClick())
		showEditor();
}

void InstrumentName::textWasEdited()
{
	ui.processor.edits().changeSound([this] { ui.processor.nameInstrument(module, {getText(), ui.modules.of(module).instrumentId()}); });
	refresh();
}

juce::TextEditor *InstrumentName::createEditorComponent()
{
	auto *editor = juce::Label::createEditorComponent();
	editor->setInputRestrictions(instrument::InstrumentNames::LONGEST);
	editor->setJustification(getJustificationType());
	return editor;
}
