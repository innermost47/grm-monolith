// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/feel/FeelBoard.h"
#include "core/feel/FeelConstants.hpp"
#include "models/window/ui.hpp"
#include "style/Skins.h"
#include "style/Textures.h"

namespace
{
	struct Control
	{
		const char *id, *help, *name = nullptr;
	};
	constexpr Control MANNER[] = {
		{instrument::feel::REACTION_ID, "How long the ensemble takes to reach a phrase that changes. A frank accent takes it along at once."},
		{instrument::feel::AFTERGLOW_ID, "How long it keeps going once nobody plays: half is lost in that time after a long climb, sooner after a few notes."}};
	constexpr Control HABITS[] = {
		{instrument::feel::REST_ID, "With nobody to follow, the strokes settle just above the drone, if there is one. Off, they come back to the written nuance.", "Rests on the drone"},
		{instrument::feel::LEARNS_ID, "It learns how firmly and how busily each musician usually plays, and answers what is more or less than that. Off, what it knows stays.", "Learns the touch"}};
}

FeelBoard::FeelBoard(UiContext &context)
{
	setName("Feel board");
	setOpaque(false);
	for (int i = 0; i < instrument::input::COUNT; ++i)
		addAndMakeVisible(*(inputs[static_cast<std::size_t>(i)] = std::make_unique<FeelInputBlock>(context, i)));
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
		addAndMakeVisible(*(modules[static_cast<std::size_t>(m)] = std::make_unique<FeelModuleBlock>(context, m)));
	const juce::Colour gold(ui::palette().gold);
	for (std::size_t i = 0; i < manner.size(); ++i)
	{
		manner[i] = std::make_unique<ParamKnob>(context, MANNER[i].id, gold);
		manner[i]->setHelp(MANNER[i].help);
		manner[i]->keepValue();
		addAndMakeVisible(*manner[i]);
	}
	for (std::size_t i = 0; i < habits.size(); ++i)
	{
		habits[i] = std::make_unique<ParamSwitch>(context, HABITS[i].id, gold);
		habits[i]->setCaption(HABITS[i].name);
		habits[i]->getButton().setTooltip(HABITS[i].help);
		addAndMakeVisible(*habits[i]);
	}
}

void FeelBoard::lay(const FeelPlan &plan)
{
	cards = plan.cards;
	cloth = {};
	setSize(plan.window.getWidth(), plan.boardHeight);
	for (std::size_t i = 0; i < modules.size(); ++i)
		modules[i]->sit(plan.modules[i]);
	for (std::size_t i = 0; i < inputs.size(); ++i)
		inputs[i]->sit(plan.inputs[i]);
	for (std::size_t i = 0; i < manner.size(); ++i)
	{
		manner[i]->setBounds(plan.manner[i]);
		habits[i]->setBounds(plan.habits[i].withSizeKeepingCentre(juce::jmin(plan.habits[i].getWidth(), habits[i]->preferredWidth()), plan.habits[i].getHeight()));
	}
	repaint();
}

void FeelBoard::paint(juce::Graphics &g)
{
	const float now = g.getInternalContext().getPhysicalPixelScaleFactor(), weave = Skins::current().matter;
	const juce::Colour colour(ui::palette().charcoal);
	if (cloth.isNull() || now != scale || weave != matter || colour != dyed)
	{
		scale = now;
		matter = weave;
		dyed = colour;
		cloth = juce::Image(juce::Image::ARGB, juce::jmax(1, juce::roundToInt(scale * static_cast<float>(getWidth()))), juce::jmax(1, juce::roundToInt(scale * static_cast<float>(getHeight()))), true);
		juce::Graphics drawn(cloth);
		drawn.addTransform(juce::AffineTransform::scale(scale));
		for (const auto &card : cards)
			Textures::fillPath(drawn, card, colour, Textures::getInstance().cloth());
	}
	g.setOpacity(1.0f);
	g.drawImage(cloth, getLocalBounds().toFloat());
}
