// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/knobs/ChoiceColumn.h"

ChoiceColumn::ChoiceColumn(UiContext &context, const juce::String &parameterId, juce::Colour colour)
	: ParamControl(context, parameterId, colour), well(accent), link(parameter, [this](float value) { kept = juce::roundToInt(value); show(); })
{
	setName(parameterId + "_icons");
	well.setName(parameterId);
	well.onChoose = [this](int value) { link.setValueAsCompleteGesture(static_cast<float>(value)); };
	addAndMakeVisible(well);
	adopt(well);
	link.sendInitialUpdate();
}

void ChoiceColumn::offer(std::vector<ui::ChoiceButton> offered)
{
	well.offer(std::move(offered));
	show();
}
