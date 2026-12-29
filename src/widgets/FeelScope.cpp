// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "FeelScope.h"
#include "../PluginProcessor.h"
#include "../core/FeelConstants.hpp"
#include "../models/ui.hpp"

namespace
{
	constexpr int EDGE = 20, GAP = 10, HEADER = 32, FOOT = 26, SIDE = 58, FOLLOW = 78, NAME_GAP = 18, DOT = 8;
	constexpr int SECONDS_STEP = 10;
	constexpr float HEARD = 0.04f; // of presence: below, nobody listens to it
}

FeelScope::FeelScope(UiContext &context) : ui(context), history(context.processor.getSequencerData().feel.past())
{
	setName("Feel energy");
	follow.setName("Follow Feel");
	follow.setClickingTogglesState(true);
	follow.setTooltip("The curves move with the music. Off, they stay still to be read: the ensemble goes on listening.");
	follow.setToggleState(ui.view.feelFollows.load(), juce::dontSendNotification);
	follow.setColour(juce::TextButton::buttonOnColourId, juce::Colour(ui::palette().warmWhite));
	follow.setColour(juce::TextButton::textColourOnId, juce::Colour(ui::palette().obsidian));
	follow.onClick = [this] { ui.view.feelFollows.store(follow.getToggleState()); };
	addAndMakeVisible(follow);
	moments.reserve(instrument::FeelHistory::COLUMNS);
	frame(0.0);
	ui.frames.add(this);
}

FeelScope::~FeelScope() { ui.frames.remove(this); }

int FeelScope::accompanist() const
{
	const int chosen = ui.view.module.load();
	return ui.processor.getSequencerData().feel.hears(chosen) ? chosen : instrument::AttackField::ROOM;
}

void FeelScope::frame(double)
{
	const bool follows = ui.view.feelFollows.load();
	if (follow.getToggleState() != follows)
		follow.setToggleState(follows, juce::dontSendNotification);
	const int whose = accompanist();
	const auto now = follows || end < 0 ? history.end() : end;
	if (now == end && whose == shown)
		return;
	shown = whose;
	if (now != end)
	{
		end = now;
		moments.clear();
		begin = end;
		while (history.holds(begin - 1) && end - begin < instrument::FeelHistory::COLUMNS - 1)
			--begin;
		for (auto at = begin; at < end; ++at)
			moments.push_back(history.read(at));
	}
	repaint();
}

void FeelScope::resized()
{
	auto area = getLocalBounds().reduced(EDGE, GAP);
	auto header = area.removeFromTop(HEADER);
	follow.setBounds(header.removeFromRight(FOLLOW));
	area.removeFromTop(GAP);
	area.removeFromBottom(FOOT);
	plot = area.withTrimmedLeft(SIDE).toFloat();
}

juce::Colour FeelScope::colourOf(int source) const
{
	return ui::moduleColour(source); // a source is known by its place
}

juce::String FeelScope::nameOf(int source) const
{
	return instrument::place::isModule(source) ? juce::String(instrument::MODULE_NAMES[source]) : ui.processor.inputNames().label(source);
}

void FeelScope::drawSource(juce::Graphics &g, int source) const
{
	const auto colour = colourOf(source);
	for (std::size_t i = 1; i < moments.size(); ++i)
	{
		const auto &from = moments[i - 1], &to = moments[i];
		const float present = std::min(from.presence[source], to.presence[source]);
		if (present < HEARD)
			continue;
		const auto at = begin + static_cast<std::int64_t>(i);
		const bool written = to.written[source];
		g.setColour(colour.withAlpha(present * (written ? 0.4f : 0.85f)));
		g.drawLine(across(at - 1), height(from.push[source]), across(at), height(to.push[source]), written ? 1.0f : 1.8f);
	}
}

void FeelScope::drawEnergy(juce::Graphics &g) const
{
	if (moments.size() < 2)
		return;
	juce::Path line, ground;
	const float left = across(begin), right = across(end - 1);
	ground.startNewSubPath(left, plot.getBottom());
	for (std::size_t i = 0; i < moments.size(); ++i)
	{
		const float x = across(begin + static_cast<std::int64_t>(i));
		ground.lineTo(x, height(moments[i].reserve[shown] * 0.5f));
		const float y = height(moments[i].energy[shown]);
		i == 0 ? line.startNewSubPath(x, y) : line.lineTo(x, y);
	}
	ground.lineTo(right, plot.getBottom());
	ground.closeSubPath();
	const juce::Colour gold(ui::palette().gold);
	g.setColour(gold.withAlpha(0.16f));
	g.fillPath(ground);
	g.setColour(gold);
	g.strokePath(line, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
	const auto tip = juce::Point<float>(right, height(moments.back().energy[shown]));
	g.fillEllipse(juce::Rectangle<float>(9.0f, 9.0f).withCentre(tip));
}

void FeelScope::drawLegend(juce::Graphics &g) const
{
	const ui::Typography type;
	const juce::Colour ink(ui::palette().warmWhite);
	auto foot = getLocalBounds().reduced(EDGE, GAP).removeFromBottom(FOOT).withTrimmedLeft(SIDE);
	g.setFont(juce::FontOptions(type.regular));
	const auto entry = [&](const juce::String &name, juce::Colour colour, float alpha)
	{
		const int width = DOT + 6 + juce::GlyphArrangement::getStringWidthInt(g.getCurrentFont(), name);
		if (width > foot.getWidth())
			return;
		auto cell = foot.removeFromLeft(width);
		foot.removeFromLeft(NAME_GAP);
		g.setColour(colour.withAlpha(alpha));
		g.fillEllipse(cell.removeFromLeft(DOT).withSizeKeepingCentre(DOT, DOT).toFloat());
		g.setColour(ink.withAlpha(juce::jmax(0.5f, alpha)));
		g.drawText(name, cell.withTrimmedLeft(6), juce::Justification::centredLeft);
	};
	if (moments.empty())
		return;
	for (int s = 0; s < instrument::FeelHistory::SOURCES; ++s)
		if (const auto &now = moments.back(); now.presence[s] >= HEARD && s != shown)
			entry(nameOf(s) + (now.written[s] ? " (written)" : ""), colourOf(s), now.presence[s]);
}

void FeelScope::paint(juce::Graphics &g)
{
	using namespace instrument;
	const auto &p = ui::palette();
	const juce::Colour ink(p.warmWhite);
	const ui::Typography type;
	ui::drawPanelFrame(g, getLocalBounds().toFloat());
	const auto header = getLocalBounds().reduced(EDGE, GAP).removeFromTop(HEADER).withTrimmedRight(FOLLOW + GAP);
	g.setColour(ink);
	g.setFont(juce::FontOptions(type.xl, juce::Font::bold));
	g.drawText(shown == AttackField::ROOM || shown < 0 ? juce::String("Energy of the ensemble") : "Energy of " + nameOf(shown), header, juce::Justification::centredLeft);
	if (plot.isEmpty())
		return;
	g.setFont(juce::FontOptions(type.small));
	for (const auto &[share, name] : {std::pair(1.0f, "Firm"), std::pair(0.5f, "As written"), std::pair(0.0f, "Light")})
	{
		g.setColour(ink.withAlpha(share == 0.5f ? 0.3f : 0.12f));
		g.drawHorizontalLine(juce::roundToInt(height(share)), plot.getX(), plot.getRight());
		g.setColour(ink.withAlpha(0.7f));
		g.drawText(name, juce::Rectangle<float>(static_cast<float>(EDGE), height(share) - 9.0f, SIDE - 6.0f, 18.0f), juce::Justification::centredLeft);
	}
	g.setColour(ink.withAlpha(0.08f));
	for (int s = SECONDS_STEP; s < FeelHistory::SPAN; s += SECONDS_STEP)
		g.drawVerticalLine(juce::roundToInt(across(end - 1 - s * FeelHistory::RATE)), plot.getY(), plot.getBottom());
	if (moments.size() < 2)
	{
		g.setColour(ink.withAlpha(0.7f));
		g.setFont(juce::FontOptions(type.regular));
		g.drawText("Switch a module on above, press Play, then play another one.", plot, juce::Justification::centred);
		return;
	}
	for (int s = 0; s < FeelHistory::SOURCES; ++s)
		if (s != shown)
			drawSource(g, s);
	drawEnergy(g);
	drawLegend(g);
}
