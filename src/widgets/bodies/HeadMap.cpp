// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/bodies/HeadMap.h"
#include "core/modules/ParameterRegistry.h"
#include "models/window/ui.hpp"

namespace
{
	constexpr float MARK = 11.0f, CHOSEN = 14.0f, EDGE = 8.0f; // px
	constexpr int CIRCLES = 4;
}

HeadMap::HeadMap(UiContext &context, int m) : ui(context), module(m), kit(context.processor, m)
{
	setName("Drum head");
	setTooltip("Where each pad lands on the head. Each can be pulled towards the centre or the rim.");
	ui.frames.add(this);
}

HeadMap::~HeadMap() { ui.frames.remove(this); }

void HeadMap::frame(double)
{
	if (const auto now = kit.signature(); std::exchange(drawn, now) != now)
		repaint();
}

void HeadMap::choose(int pad)
{
	if (std::exchange(chosen, pad) != pad)
		repaint();
}

juce::Rectangle<float> HeadMap::head() const
{
	const float side = static_cast<float>(juce::jmin(getWidth(), getHeight())) - 2.0f * EDGE;
	return getLocalBounds().toFloat().withSizeKeepingCentre(side, side);
}

juce::Point<float> HeadMap::at(int pad, double landing) const
{
	const float angle = juce::MathConstants<float>::twoPi * static_cast<float>(pad) / static_cast<float>(instrument::DRUM_PADS);
	return head().getCentre().getPointOnCircumference(0.5f * head().getWidth() * static_cast<float>(landing), angle);
}

int HeadMap::markAt(juce::Point<float> position) const
{
	int found = -1;
	float nearest = 1.6f * CHOSEN;
	for (int pad = 0; pad < instrument::DRUM_PADS; ++pad)
		if (kit.stroke(pad).plays())
			if (const float d = position.getDistanceFrom(markOf(pad)) - (pad == chosen ? 3.0f : 0.0f); d < nearest)
			{
				nearest = d;
				found = pad;
			}
	return found;
}

void HeadMap::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	const auto disc = head();
	const auto colour = ui::moduleColour(module);
	g.setColour(juce::Colour(p.obsidian));
	g.fillEllipse(disc);
	g.setColour(juce::Colour(p.steelGrey).withAlpha(0.25f));
	for (int i = 1; i <= CIRCLES; ++i)
		g.drawEllipse(disc.withSizeKeepingCentre(disc.getWidth() * static_cast<float>(i) / CIRCLES, disc.getWidth() * static_cast<float>(i) / CIRCLES), i == CIRCLES ? 1.8f : 1.0f);
	if (!kit.plays())
		return;
	g.setFont(juce::FontOptions(ui::Typography{}.small, juce::Font::bold));
	const auto mark = [&](int pad)
	{
		const auto stroke = kit.stroke(pad);
		if (!stroke.plays())
			return;
		const bool lit = pad == chosen;
		const float radius = lit ? CHOSEN : MARK;
		const auto spot = juce::Rectangle<float>(2.0f * radius, 2.0f * radius).withCentre(markOf(pad));
		g.setColour(lit ? colour : colour.interpolatedWith(juce::Colour(p.obsidian), 0.65f));
		g.fillEllipse(spot);
		g.setColour(juce::Colour(lit ? p.obsidian : p.warmWhite));
		g.drawText(kit.labelOf(pad), spot, juce::Justification::centred, false);
	};
	for (int pad = 0; pad < instrument::DRUM_PADS; ++pad)
		if (pad != chosen)
			mark(pad);
	mark(chosen); // over the others
}

void HeadMap::mouseDown(const juce::MouseEvent &e)
{
	const int pad = markAt(e.position);
	if (pad < 0 || !kit.plays())
		return;
	choose(pad);
	if (onChoose)
		onChoose(pad);
	held = ui.state.getParameter(instrument::ParameterRegistry::modulePrefix(module) + instrument::ParameterRegistry::padId(pad, instrument::PAD_PLACE_ID));
	held->beginChangeGesture();
	before = held->convertFrom0to1(held->getValue());
	grab = e.position.getDistanceFrom(head().getCentre());
}

void HeadMap::mouseDrag(const juce::MouseEvent &e)
{
	if (held == nullptr)
		return;
	const float out = (e.position.getDistanceFrom(head().getCentre()) - grab) / (0.5f * head().getWidth());
	held->setValueNotifyingHost(held->convertTo0to1(juce::jlimit(-1.0f, 1.0f, before + out)));
	repaint();
}

void HeadMap::mouseUp(const juce::MouseEvent &)
{
	if (auto *parameter = std::exchange(held, nullptr))
		parameter->endChangeGesture();
}
