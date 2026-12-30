// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/gestures/GestureMoveRow.h"
#include "PluginProcessor.h"
#include "core/gestures/GestureMoves.h"
#include "models/window/ui.hpp"
#include "style/IconLibrary.h"
#include "style/Theme.hpp"
#include "widgets/gestures/GestureNames.h"

namespace { constexpr int DOT = 9, ICON = 19, AMOUNT = 92, CROSS = 28, GAP = 8; }

GestureMoveRow::GestureMoveRow(UiContext &context, int module, int slot, int route)
	: held(instrument::GestureMoves(context.state, module, slot).at(route)), name(gestureNames::route(context.modules, module, held)),
	  icon(gestureNames::icon(context.modules, held.module, held.target)),
	  amount(context, instrument::GestureMoves(context.state, module, slot).amountId(route), ui::moduleColour(held.module), ParamKnob::Value::Beside),
	  drop(ui::IconId::cross, "Stop moving " + name)
{
	setName("Move " + name);
	amount.setText([](double share) { return gestureNames::signedShare(share); });
	amount.getSlider().setTooltip("How much of the gesture " + name + " takes, and which way");
	grm::CustomLookAndFeel::setSigned(amount.getSlider());
	drop.setName("Drop " + name);
	drop.setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
	drop.onClick = [&context, module, slot, route]
	{
		context.processor.edits().changeSound([&] { instrument::GestureMoves(context.state, module, slot).drop(route); });
	};
	addAndMakeVisible(amount);
	addAndMakeVisible(drop);
}

void GestureMoveRow::paint(juce::Graphics &g)
{
	g.setColour(juce::Colour(ui::palette().obsidian).withAlpha(0.45f));
	g.fillRoundedRectangle(getLocalBounds().toFloat(), ui::CONTROL_CORNER);
	auto area = getLocalBounds().withTrimmedLeft(GAP + 2);
	g.setColour(ui::moduleColour(held.module));
	g.fillEllipse(area.removeFromLeft(DOT).withSizeKeepingCentre(DOT, DOT).toFloat());
	area.removeFromLeft(GAP);
	IconLibrary::getInstance().draw(g, icon, area.removeFromLeft(ICON).withSizeKeepingCentre(ICON, ICON).toFloat(), juce::Colour(ui::palette().warmWhite));
	g.setColour(ui::moduleInk(held.module));
	g.setFont(juce::FontOptions(ui::Typography{}.regular));
	g.drawFittedText(name, text, juce::Justification::centredLeft, 1, 0.7f);
}

void GestureMoveRow::resized()
{
	auto area = getLocalBounds().withTrimmedLeft(3 * GAP + 2 + DOT + ICON);
	drop.setBounds(area.removeFromRight(CROSS).withSizeKeepingCentre(CROSS, CROSS));
	amount.setBounds(area.removeFromRight(AMOUNT).reduced(0, 2));
	text = area;
}
