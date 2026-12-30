// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/room/RoomKeySettings.h"
#include "core/modules/ParameterRegistry.h"
#include "models/window/ui.hpp"

namespace
{
	constexpr int CAPTION = 18, GAP = 6;
	constexpr float CURVE_SHARE = 0.42f, PHASE_SHARE = 0.22f; // of the width
	juce::String idOf(int module, const char *suffix) { return juce::String(instrument::ParameterRegistry::modulePrefix(module)) + suffix; }
}

RoomKeySettings::RoomKeySettings(UiContext &context, int module)
	: curve(context, module), phase(context, idOf(module, instrument::roomkeys::PHASE_ID), ui::moduleColour(module), juce::Justification::centred),
	  repeats(context, idOf(module, instrument::roomkeys::REPEATS_ID), ui::moduleColour(module)),
	  curveLink(*context.state.getParameter(idOf(module, instrument::roomkeys::CURVE_ID)), [this](float value)
	  {
		  turns = instrument::RoomKeyShape::turns(juce::roundToInt(value));
		  refresh();
	  }),
	  mode(context.state, [this](bool, bool isKeyed)
	  {
		  keyed = isKeyed;
		  refresh();
	  })
{
	setName("Key curve");
	phase.textOf = [](double degrees) { return juce::String(juce::roundToInt(degrees)) + juce::String::fromUTF8("\xc2\xb0"); };
	phase.getSlider().setTooltip("Moves this module's curve along the keyboard, on top of the room's phase. A full turn is one repeat.");
	repeats.getPill().setTooltip("How often this module's curve comes back along the keyboard");
	for (auto *part : std::initializer_list<juce::Component *>{&curve, &phase, &repeats})
		addAndMakeVisible(part);
	curveLink.sendInitialUpdate();
}

void RoomKeySettings::refresh()
{
	curve.setEnabled(keyed);
	phase.setEnabled(keyed && turns);
	repeats.setEnabled(keyed && turns);
	repaint();
}

void RoomKeySettings::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	const auto pill = phase.getBounds().toFloat();
	g.setColour(juce::Colour(p.charcoalLight).withMultipliedAlpha(phase.isEnabled() ? 1.0f : 0.4f));
	g.fillRoundedRectangle(pill, juce::jmin(ui::CONTROL_CORNER, pill.getHeight() * 0.5f));
	g.setFont(juce::FontOptions(ui::Typography{}.regular));
	for (const auto &[text, part] : {std::pair<const char *, const juce::Component *>{"Curve", &curve}, {"Phase", &phase}, {"Repeats", &repeats}})
	{
		g.setColour(juce::Colour(p.mediumGrey).withMultipliedAlpha(part->isEnabled() ? 1.0f : 0.5f));
		g.drawText(text, part->getBounds().withY(0).withHeight(CAPTION), juce::Justification::centredLeft);
	}
}

void RoomKeySettings::resized()
{
	auto area = getLocalBounds().withTrimmedTop(CAPTION);
	const int width = area.getWidth() - 2 * GAP;
	curve.setBounds(area.removeFromLeft(juce::roundToInt(CURVE_SHARE * static_cast<float>(width))));
	area.removeFromLeft(GAP);
	phase.setBounds(area.removeFromLeft(juce::roundToInt(PHASE_SHARE * static_cast<float>(width))));
	area.removeFromLeft(GAP);
	repeats.setBounds(area);
}
