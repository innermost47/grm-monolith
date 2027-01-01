// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/mapping/MappingVeil.h"
#include "PluginProcessor.h"
#include "core/modules/ParameterRegistry.h"
#include "style/TextWidth.h"
#include "widgets/keys/MidiButtonMenu.h"
#include "widgets/mapping/MappingNames.h"

using instrument::MappingTarget;

namespace
{
	constexpr float CORNER = 9.0f, TAG = 16.0f, WORDS = 12.0f; // px
}

MappingVeil::MappingVeil(UiContext &context, juce::Component &window) : ui(context), over(window)
{
	setName("Mapping veil");
	setMouseCursor(juce::MouseCursor::PointingHandCursor);
}

juce::String MappingVeil::controlOf(const MappingTarget &target) const
{
	const auto &learn = ui.processor.getMidiLearnManager();
	const auto said = [](const juce::String &first, std::size_t many) { return first + (many > 1 ? " +" + juce::String(many - 1) : juce::String()); };
	if (target.isKnob())
	{
		const int first = learn.mapping(target.index);
		return first < 0 ? juce::String() : said(learn.label(first), static_cast<std::size_t>(learn.mappingCount(target.index)));
	}
	const auto pads = learn.buttons().controlsOf(target.index);
	return pads.empty() ? juce::String() : said(learn.buttons().describe(pads.front(), false), pads.size());
}

void MappingVeil::follow()
{
	const auto &learn = ui.processor.getMidiLearnManager();
	std::vector<Shown> now;
	for (const auto &spot : ui.spots.in(over))
		now.push_back({spot, controlOf(spot.target), learn.isLearning(spot.target)});
	const bool waits = std::any_of(now.begin(), now.end(), [](const auto &one) { return one.waits; });
	const bool same = now == spots && (!waits || bright == ui.blink);
	bright = ui.blink;
	spots = std::move(now);
	if (!same)
		repaint();
}

void MappingVeil::point(const MappingTarget &target)
{
	if (std::exchange(pointed, target) != target)
		repaint();
}

const MappingVeil::Shown *MappingVeil::spotAt(juce::Point<int> position) const
{
	const Shown *found = nullptr;
	const auto size = [](const Shown &one) { return one.spot.area.getWidth() * one.spot.area.getHeight(); };
	for (const auto &one : spots)
		if (one.spot.area.contains(position) && (found == nullptr || size(one) < size(*found)))
			found = &one;
	return found;
}

void MappingVeil::mouseMove(const juce::MouseEvent &e)
{
	const auto *one = spotAt(e.getPosition());
	point(one != nullptr ? one->spot.target : MappingTarget{});
	if (one == nullptr)
		return;
	const auto &target = one->spot.target;
	setTooltip(MappingNames::of(ui, target) + ". " + (one->waits ? "Move a control, or hit a pad. A click gives up." : "A click, then a move of a control or a hit on a pad, links the two. Right-click: its menu."));
}

void MappingVeil::mouseDown(const juce::MouseEvent &e)
{
	const auto *one = spotAt(e.getPosition());
	if (one == nullptr)
		return;
	const auto target = one->spot.target;
	if (e.mods.isPopupMenu())
	{
		if (target.isKnob())
			ui.learn(instrument::ParameterRegistry::definitions()[static_cast<std::size_t>(target.index)].id, one->spot.on);
		else
			MidiButtonMenu::show(ui, *this, one->spot.area, target.index);
		return;
	}
	auto &learn = ui.processor.getMidiLearnManager();
	const bool again = learn.isLearning(target);
	learn.cancelLearn();
	learn.buttons().cancel();
	if (!again)
		learn.learn(target);
	if (onPick)
		onPick(target);
}

void MappingVeil::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	const juce::Font font{juce::FontOptions(WORDS, juce::Font::bold)};
	g.setFont(font);
	for (const auto &one : spots)
	{
		const auto area = one.spot.area.toFloat().reduced(1.0f);
		const bool linked = one.control.isNotEmpty(), lit = one.spot.target == pointed;
		const auto colour = juce::Colour(one.waits ? p.amber : p.gold);
		g.setColour(colour.withAlpha(one.waits ? (bright ? 0.5f : 0.2f) : linked ? 0.3f : 0.1f));
		g.fillRoundedRectangle(area, CORNER);
		g.setColour(lit ? juce::Colour(p.warmWhite) : colour.withAlpha(one.waits || linked ? 1.0f : 0.4f));
		g.drawRoundedRectangle(area, CORNER, one.waits || lit ? 2.0f : 1.0f);
		if (!linked && !one.waits)
			continue;
		const auto text = one.waits ? juce::String("Move or hit") : one.control;
		const auto tag = juce::Rectangle<float>(static_cast<float>(ui::textWidth(font, text)) + 10.0f, TAG).withCentre({area.getCentreX(), area.getY()}) // on its edge: what it shows stays in sight
							 .constrainedWithin(getLocalBounds().toFloat());
		g.setColour(one.waits ? juce::Colour(p.amber) : juce::Colour(p.goldLight));
		g.fillRoundedRectangle(tag, 0.5f * TAG);
		g.setColour(juce::Colour(p.obsidian));
		g.drawText(text, tag, juce::Justification::centred);
	}
}
