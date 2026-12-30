// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "style/IconLibrary.h"
#include "style/Assets.h"
#include "core/modules/ModuleControls.h"
#include "models/window/ChoiceIconSet.hpp"

const IconLibrary& IconLibrary::getInstance()
{
	static const IconLibrary instance;
	return instance;
}

IconLibrary::IconLibrary()
{
	for (const auto& entry : ICON_FILES)
		choiceIcons.emplace(entry.file, icons[static_cast<std::size_t>(entry.id)] = load(entry.file));
	for (const auto& set : ui::choiceIconSets())
		for (const auto* file : set.files)
			if (*file != 0)
				choiceIcons.emplace(file, load(file));
	for (const auto& meaning : instrument::ModuleControls::targetMeanings())
	{
		const auto file = ui::targetIcon(meaning);
		choiceIcons.emplace(file, load(file.c_str()));
	}
}

Icon IconLibrary::load(const char* file)
{
	const auto svg = Assets::svg(file);
	if (svg == nullptr)
		return {};

	Icon icon;
	icon.canvas = readCanvas(*svg);
	svg->setAttribute("width", icon.canvas.getWidth());
	svg->setAttribute("height", icon.canvas.getHeight());
	if (const auto drawable = juce::Drawable::createFromSVG(*svg))
		icon.outline = drawable->getOutlineAsPath();
	return icon;
}

juce::Rectangle<float> IconLibrary::readCanvas(const juce::XmlElement& svg)
{
	const auto viewBox = juce::StringArray::fromTokens(svg.getStringAttribute("viewBox"), " ,", "");
	if (viewBox.size() == 4)
		return { viewBox[0].getFloatValue(), viewBox[1].getFloatValue(), viewBox[2].getFloatValue(), viewBox[3].getFloatValue() };
	return { 0.0f, 0.0f, (float)svg.getDoubleAttribute("width"), (float)svg.getDoubleAttribute("height") };
}

const Icon& IconLibrary::get(IconId id) const
{
	return icons[static_cast<std::size_t>(id)];
}

bool IconLibrary::isLoaded(IconId id) const
{
	const auto& icon = get(id);
	return !icon.outline.isEmpty() && !icon.canvas.isEmpty();
}

void IconLibrary::draw(juce::Graphics& g, IconId id, juce::Rectangle<float> area, juce::Colour colour) const
{
	drawIcon(g, get(id), area, colour);
}

bool IconLibrary::isLoaded(const std::string& file) const
{
	const auto found = choiceIcons.find(file);
	return found != choiceIcons.end() && !found->second.outline.isEmpty() && !found->second.canvas.isEmpty();
}

void IconLibrary::draw(juce::Graphics& g, const std::string& file, juce::Rectangle<float> area, juce::Colour colour) const
{
	if (const auto found = choiceIcons.find(file); found != choiceIcons.end())
		drawIcon(g, found->second, area, colour);
}

void IconLibrary::drawIcon(juce::Graphics& g, const Icon& icon, juce::Rectangle<float> area, juce::Colour colour)
{
	if (icon.outline.isEmpty() || icon.canvas.isEmpty() || area.isEmpty())
		return;

	const auto fit = juce::RectanglePlacement(juce::RectanglePlacement::centred).getTransformToFit(icon.canvas, area);
	g.setColour(colour);
	g.fillPath(icon.outline, fit);
}
