// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "FeelPage.h"
#include "../PluginProcessor.h"
#include "../core/FeelConstants.hpp"
#include "../core/ParameterRegistry.h"
#include "../models/ui.hpp"

namespace
{
	constexpr int GAP = 10, EDGE = 20, SWITCH_HEIGHT = 32, ENSEMBLE_HEIGHT = 48, ENSEMBLE_NAME = 150, STATUS = 170, ANSWERS_HEIGHT = 112, SIDE_MOST = 440;
	struct Control
	{
		const char *id, *help, *name = nullptr;
	};
	constexpr Control MANNER[] = {
		{instrument::feel::REACTION_ID, "How long the ensemble takes to reach a phrase that changes. A frank accent takes it along at once."},
		{instrument::feel::AFTERGLOW_ID, "How long it keeps going once nobody plays: half is lost in that time after a long climb, sooner after a few notes."},
		{instrument::feel::DEPTH_ID, "How far the strokes move away from what is written. At 0, the part is played as it is."}};
	constexpr Control HABITS[] = {
		{instrument::feel::REST_ID, "With nobody to follow, the strokes settle just above the drone, if there is one. Off, they come back to the written nuance.", "Rests on the drone"},
		{instrument::feel::LEARNS_ID, "It learns how firmly and how busily each musician usually plays, and answers what is more or less than that. Off, what it knows stays.", "Learns the touch"}};
}

FeelPage::FeelPage(UiContext &context) : ui(context), scope(context), inputs(context)
{
	setName("Feel");
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
	{
		followers[m] = std::make_unique<ParamSwitch>(ui, juce::String(instrument::ParameterRegistry::modulePrefix(m)) + instrument::feel::ON, ui::moduleColour(m));
		followers[m]->setCaption(instrument::MODULE_NAMES[m]);
		followers[m]->getButton().setTooltip("While the song plays, its written part follows what is played on the other modules and the inputs.");
		addAndMakeVisible(*followers[m]);
	}
	const juce::Colour gold(ui::palette().gold);
	for (std::size_t i = 0; i < manner.size(); ++i)
	{
		manner[i] = std::make_unique<ParamKnob>(ui, MANNER[i].id, gold);
		manner[i]->setHelp(MANNER[i].help);
		addAndMakeVisible(*manner[i]);
	}
	for (std::size_t i = 0; i < habits.size(); ++i)
	{
		habits[i] = std::make_unique<ParamSwitch>(ui, HABITS[i].id, gold);
		habits[i]->setCaption(HABITS[i].name);
		habits[i]->getButton().setTooltip(HABITS[i].help);
		addAndMakeVisible(*habits[i]);
	}
	addAndMakeVisible(scope);
	addAndMakeVisible(inputs);
	frame(0.0);
	ui.frames.add(this);
}

FeelPage::~FeelPage() { ui.frames.remove(this); }

void FeelPage::frame(double)
{
	auto &data = ui.processor.getSequencerData();
	const bool playing = ui.processor.isHostDriven() ? data.hostPlaying.load() : data.isPlaying.load();
	bool following = false;
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
	{
		followers[m]->setEnabled(!ui.modules.of(m).isTanpura()); // it keeps its own turn
		following |= followers[m]->isEnabled() && followers[m]->getButton().getToggleState();
	}
	const juce::String state = !following ? "No module follows" : !playing ? "Stopped" : "Listening";
	if (state != status)
	{
		status = state;
		repaint(ensemble);
	}
}

void FeelPage::resized()
{
	auto area = getLocalBounds();
	ensemble = area.removeFromTop(ENSEMBLE_HEIGHT);
	area.removeFromTop(GAP);
	auto line = ensemble.reduced(EDGE, 0).withTrimmedLeft(ENSEMBLE_NAME).withTrimmedRight(STATUS);
	const int share = line.getWidth() / static_cast<int>(followers.size());
	for (auto &one : followers)
		one->setBounds(line.removeFromLeft(share).withSizeKeepingCentre(share - GAP, SWITCH_HEIGHT));
	inputs.setBounds(area.removeFromRight(juce::jmin(SIDE_MOST, area.getWidth() / 3)));
	area.removeFromRight(GAP);
	answers = area.removeFromBottom(ANSWERS_HEIGHT);
	area.removeFromBottom(GAP);
	scope.setBounds(area);
	auto row = answers.reduced(EDGE, GAP);
	auto dials = row.removeFromLeft(row.getWidth() / 2);
	for (auto &knob : manner)
		knob->setBounds(dials.removeFromLeft(answers.reduced(EDGE, GAP).getWidth() / 2 / static_cast<int>(manner.size())));
	row.removeFromLeft(EDGE);
	auto levers = row.withSizeKeepingCentre(row.getWidth(), SWITCH_HEIGHT * static_cast<int>(habits.size()) + GAP);
	for (auto &one : habits)
	{
		one->setBounds(levers.removeFromTop(SWITCH_HEIGHT));
		levers.removeFromTop(GAP);
	}
}

void FeelPage::paint(juce::Graphics &g)
{
	const ui::Typography type;
	ui::drawPanelFrame(g, ensemble.toFloat());
	ui::drawPanelFrame(g, answers.toFloat());
	auto line = ensemble.reduced(EDGE, 0);
	g.setFont(juce::FontOptions(type.regular));
	g.setColour(juce::Colour(ui::palette().warmWhite));
	g.drawText("Follow the others", line.removeFromLeft(ENSEMBLE_NAME), juce::Justification::centredLeft);
	g.setColour(juce::Colour(ui::palette().cyan));
	g.drawText(status, line.removeFromRight(STATUS), juce::Justification::centredRight);
}
