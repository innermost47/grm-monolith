// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "ModuleCard.h"
#include "../PluginProcessor.h"
#include "../core/ModuleInstrument.h"
#include "../core/ParameterRegistry.h"
#include "../core/VocalConstants.hpp"
#include "../models/ModuleGeom.hpp"
#include "pages/ModulePages.h"
#include "pages/SourcePage.h"

namespace
{
	constexpr int HEAD = 42, PILL = 38, GAP = 6, PAD = 9, COLUMNS = 3, MAX_ROWS = 3, KNOB_ROW = 72, GESTURES = 118;
	constexpr int BODY_MIN = 84, BODY_MAX = 170;
	// The first ones that are heard on this body are shown; Focus has them all.
	constexpr const char *KNOBS[] = {"size", "thickness", "tension", "shape", instrument::vocal::HARMONIC_ID, "pos", "force", "hardness", "pitch",
									 "loss", "release", "tilt", "pickup", "detune", "key_spread"};
}

ModuleCard::ModuleCard(UiContext &context, int m)
	: ui(context), module(m), prefix(instrument::ParameterRegistry::modulePrefix(m)), watcher(context.state, prefix, [this] { refresh(); }),
	  power(context.state, prefix, ui::moduleColour(m)), settings(ui::IconId::settings, "Open the settings of this module in Focus: its instrument, its keys, its timing"), sounds(context, m),
	  focus(instrument::MODULE_NAMES[m]), body(context, m), geom(context, prefix + "geom", ui::moduleColour(m), instrument::GEOM_OFF + 1),
	  material(context, prefix + "material", ui::moduleColour(m)), exciter(context, prefix + "exciter", ui::moduleColour(m)),
	  gestures(context, watcher, m, GestureSlot::Layout::Card)
{
	setName(prefix + "card");
	settings.setName(prefix + "settings");
	settings.setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
	sounds.setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
	settings.onClick = [this] { ModulePages::open(ui, module, ModulePages::instrumentOf(watcher)); };
	focus.setTooltip("Open this module in Focus");
	focus.setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
	focus.setColour(juce::TextButton::textColourOffId, ui::moduleInk(module));
	focus.onClick = [this] { ui.show(instrument::MainView::Focus, module); };
	source.setName(prefix + "source");
	source.onClick = [this] { ModulePages::open(ui, module, instrument::FocusTopic::Source); };
	power.addMouseListener(this, true);
	geom.onPick = [this] { power.switchOn(); };
	body.setHead(HEAD);
	for (auto *part : std::initializer_list<juce::Component *>{&body, &power, &settings, &sounds, &focus, &geom, &material, &exciter, &gestures})
		addAndMakeVisible(part);
	addChildComponent(source);
	for (const auto *suffix : KNOBS)
	{
		knobs.push_back(std::make_unique<ParamKnob>(ui, prefix + suffix, ui::moduleColour(module)));
		addChildComponent(*knobs.back());
	}
	refresh();
}

void ModuleCard::refresh()
{
	const bool off = watcher.bodyOff();
	settings.setVisible(!off);
	source.setVisible(!off && SourcePage::has(watcher.exciter()));
	source.setButtonText(SourcePage::nameOf(watcher.exciter()));
	material.setEnabled(watcher.view("material").heard);
	geom.setAlpha(off ? 0.5f : 1.0f);
	exciter.setEnabled(!off);
	gestures.setEnabled(!off && watcher.hasDirectInput());
	gestures.setAlpha(gestures.isEnabled() ? 1.0f : 0.45f);
	const auto wanted = off ? std::string() : instrument::ModuleInstrument::suffix(geom.getChoice(), watcher.exciter(), ui.state.getRawParameterValue(prefix + "keytrack")->load() >= 0.5f);
	if (wanted != instrumentId || (instrument == nullptr) != wanted.empty())
	{
		instrumentId = wanted;
		instrument.reset();
		if (!wanted.empty())
		{
			instrument = std::make_unique<InstrumentMenu>(ui, module, wanted);
			addAndMakeVisible(*instrument);
		}
	}
	for (std::size_t i = 0; i < knobs.size(); ++i)
		knobs[i]->setView(watcher.view(KNOBS[i]));
	gestures.refresh();
	resized();
	repaint();
}

void ModuleCard::paint(juce::Graphics &g)
{
	ui::drawModuleFrame(g, getLocalBounds().toFloat(), module);
	// The well its body lives in, round like the card at the top.
	juce::Path well;
	well.addRoundedRectangle(0.0f, 0.0f, static_cast<float>(getWidth()), static_cast<float>(body.getBottom()), ui::PANEL_CORNER, ui::PANEL_CORNER, true, true, false, false);
	g.setColour(ui::moduleWell(module));
	g.fillPath(well);
}

void ModuleCard::resized()
{
	auto area = getLocalBounds();
	const int fixed = HEAD + 2 * (PILL + GAP) + GESTURES + GAP;
	const int rows = juce::jlimit(0, MAX_ROWS, (area.getHeight() - fixed - BODY_MIN) / ParamKnob::MIN_HEIGHT);
	const int spare = area.getHeight() - fixed - rows * ParamKnob::MIN_HEIGHT;
	const int bodyHeight = juce::jlimit(BODY_MIN, BODY_MAX, spare * 3 / 5 + 20);
	auto head = area.removeFromTop(HEAD);
	body.setBounds(area.removeFromTop(juce::jmin(bodyHeight, juce::jmax(0, area.getHeight() - (fixed - HEAD)))).withTop(0));
	head.reduce(PAD, 0);
	power.setBounds(head.removeFromLeft(44).withSizeKeepingCentre(44, 24));
	settings.setBounds(head.removeFromRight(30).withSizeKeepingCentre(30, 30));
	sounds.setBounds(head.removeFromRight(30).withSizeKeepingCentre(30, 30));
	source.setBounds(head.removeFromRight(62).withSizeKeepingCentre(58, 28));
	focus.setBounds(head.withWidth(74).withSizeKeepingCentre(74, 30));

	area.reduce(PAD, 0);
	area.removeFromTop(GAP);
	const auto pair = [](juce::Rectangle<int> row, juce::Component &left, juce::Component *right)
	{
		if (right == nullptr)
			return left.setBounds(row);
		left.setBounds(row.removeFromLeft((row.getWidth() - GAP) / 2));
		row.removeFromLeft(GAP);
		right->setBounds(row);
	};
	pair(area.removeFromTop(PILL), geom, &material);
	gestures.setBounds(area.removeFromBottom(GESTURES + GAP).withTrimmedBottom(GAP));
	area.removeFromBottom(GAP);
	pair(area.removeFromBottom(PILL), exciter, instrument.get());
	int shown = 0;
	const int height = rows > 0 ? juce::jmin(KNOB_ROW + 12, area.getHeight() / rows) : 0;
	area = area.withSizeKeepingCentre(area.getWidth(), height * rows);
	for (auto &knob : knobs)
	{
		const bool fits = knob->isEnabled() && shown < rows * COLUMNS;
		knob->setVisible(fits);
		if (!fits)
			continue;
		const int column = shown % COLUMNS, row = shown / COLUMNS;
		knob->setBounds(area.getX() + area.getWidth() * column / COLUMNS, area.getY() + row * height, area.getWidth() / COLUMNS, height);
		++shown;
	}
}

void ModuleCard::mouseDown(const juce::MouseEvent &e)
{
	if (e.mods.isPopupMenu() && e.eventComponent == &power && ui.learn)
		ui.learn(power.getName(), &power);
}
