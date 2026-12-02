// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "IconChoiceSelector.h"
#include "../models/ChoiceIconSet.hpp"
#include "../style/IconLibrary.h"

namespace
{
	constexpr float CELL_GAP = 2.0f;
	constexpr float CELL_CORNER = 3.0f;
	constexpr float ICON_INSET = 0.18f; // part of the cell left around the glyph
}

IconChoiceSelector::IconChoiceSelector(juce::AudioProcessorValueTreeState &apvts, const juce::String &paramId, juce::Colour accentColour)
	: accent(accentColour)
{
	auto *parameter = apvts.getParameter(paramId);
	jassert(parameter != nullptr);
	names = parameter->getAllValueStrings();
	if (const auto *set = ui::findChoiceIconSet(paramId.toStdString()))
		files.assign(set->files.begin(), set->files.end());
	jassert(static_cast<int>(files.size()) == names.size());

	attachment = std::make_unique<juce::ParameterAttachment>(*parameter, [this](float value)
															 { showSelection(value); });
	attachment->sendInitialUpdate();
}

juce::String IconChoiceSelector::getSelectedName() const
{
	return juce::isPositiveAndBelow(selected, names.size()) ? names[selected] : juce::String();
}

juce::String IconChoiceSelector::caption(const juce::String &parameterName) const
{
	return parameterName + juce::String(juce::CharPointer_UTF8(ui::LABEL_SEPARATOR)) + getSelectedName();
}

void IconChoiceSelector::showSelection(float value)
{
	const int index = juce::jlimit(0, juce::jmax(0, names.size() - 1), juce::roundToInt(value));
	if (index == selected)
		return;
	selected = index;
	repaint();
	if (onChange)
		onChange();
}

juce::Rectangle<float> IconChoiceSelector::cellBounds(int index) const
{
	const int count = juce::jmax(1, names.size());
	const auto area = getLocalBounds().toFloat();
	const float width = (area.getWidth() - CELL_GAP * static_cast<float>(count - 1)) / static_cast<float>(count);
	return {area.getX() + static_cast<float>(index) * (width + CELL_GAP), area.getY(), width, area.getHeight()};
}

int IconChoiceSelector::cellAt(juce::Point<float> position) const
{
	for (int i = 0; i < names.size(); ++i)
	{
		if (cellBounds(i).contains(position))
			return i;
	}
	return -1;
}

void IconChoiceSelector::paint(juce::Graphics &g)
{
	const bool enabled = isEnabled();
	for (int i = 0; i < names.size(); ++i)
	{
		const auto cell = cellBounds(i);
		const bool isSelected = i == selected;
		const bool isHovered = i == hovered && enabled;

		g.setColour(juce::Colour(isSelected ? palette.charcoalLight : palette.charcoalDark));
		g.fillRoundedRectangle(cell, CELL_CORNER);
		g.setColour(isSelected ? accent.withAlpha(enabled ? 0.9f : 0.35f) : juce::Colour(palette.darkGrey).withAlpha(0.6f));
		g.drawRoundedRectangle(cell.reduced(0.5f), CELL_CORNER, isSelected ? 1.2f : 0.6f);

		juce::Colour glyph = isSelected ? accent : juce::Colour(isHovered ? palette.warmWhite : palette.mediumGrey);
		if (!enabled)
			glyph = glyph.withAlpha(0.35f);
		const float side = juce::jmin(cell.getWidth(), cell.getHeight());
		const auto glyphArea = cell.withSizeKeepingCentre(side, side).reduced(side * ICON_INSET);
		if (juce::isPositiveAndBelow(i, static_cast<int>(files.size())))
			IconLibrary::getInstance().draw(g, files[static_cast<size_t>(i)], glyphArea, glyph);
	}
}

void IconChoiceSelector::setHovered(int index)
{
	if (index == hovered)
		return;
	hovered = index;
	setTooltip(juce::isPositiveAndBelow(index, names.size()) ? names[index] : juce::String());
	repaint();
}

void IconChoiceSelector::mouseMove(const juce::MouseEvent &e)
{
	setHovered(cellAt(e.position));
}

void IconChoiceSelector::mouseExit(const juce::MouseEvent &)
{
	setHovered(-1);
}

void IconChoiceSelector::mouseDown(const juce::MouseEvent &e)
{
	if (e.mods.isPopupMenu() || !isEnabled())
		return;
	const int index = cellAt(e.position);
	if (index >= 0 && index != selected)
		attachment->setValueAsCompleteGesture(static_cast<float>(index));
}
