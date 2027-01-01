// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/bodies/SympathyGraph.h"
#include "widgets/mapping/MappingNames.h"
#include "core/mix/InputConstants.hpp"
#include "PluginProcessor.h"
#include "core/modules/ParameterRegistry.h"
#include "models/window/ui.hpp"
#include "style/BrushStroke.h"
#include "widgets/modules/ModuleCircle.h"

namespace
{
	constexpr float NODE = 21.0f, SMALL_NODE = 11.0f, HOLD = 16.0f, TRAVEL = 140.0f; // px: radius, reach of the mouse, pull for the whole range
	constexpr float NODE_SHARE = 0.13f; // of the height
}

SympathyGraph::SympathyGraph(UiContext &context) : ui(context)
{
	setName("Sympathy");
	group.setName("Sympathy source");
	group.addItem("Modules", 1);
	for (int i = 0; i < instrument::input::COUNT; ++i)
		group.addItem(ui.processor.inputNames().label(instrument::place::FIRST_INPUT + i), i + 2);
	group.setSelectedId(1, juce::dontSendNotification);
	group.onChange = [this] { connect(group.getSelectedId() == 1 ? -1 : instrument::place::FIRST_INPUT + group.getSelectedId() - 2); };
	addAndMakeVisible(group);
	connect(-1);
	ui.frames.add(this);
}

void SympathyGraph::resized()
{
	group.setBounds(getLocalBounds().removeFromTop(static_cast<int>(TITLE)).reduced(10, 4).removeFromRight(126));
}

void SympathyGraph::connect(int source)
{
	if (pulled >= 0)
		threads[static_cast<std::size_t>(pulled)].parameter->endChangeGesture();
	hovered = pulled = -1;
	input = source;
	threads.clear();
	for (int a = 0; a < instrument::NUM_MODULES; ++a)
		for (int b = input < 0 ? a + 1 : input; b < (input < 0 ? instrument::NUM_MODULES : input + 1); ++b)
		{
			const juce::String id(instrument::ParameterRegistry::couplingId(a, b));
			threads.push_back({a, b, id, ui.state.getParameter(id)});
			ui.spots.add(*this, MappingNames::knob(id), [this, id]
			{
				const auto thread = std::find_if(threads.begin(), threads.end(), [&id](const auto &one) { return one.id == id; });
				return thread == threads.end() ? juce::Rectangle<int>() : juce::Rectangle<float>(40.0f, 24.0f).withCentre(labelAt(thread->from, thread->to)).toNearestInt();
			});
		}
	repaint();
}

SympathyGraph::~SympathyGraph() { ui.frames.remove(this); }

juce::Point<float> SympathyGraph::centreOf(int module) const
{
	if (instrument::input::external(module))
		return sheet().getCentre();
	const float r = node();
	return ModuleCircle::place(sheet().reduced(r + 18.0f, r * 1.65f), module);
}

float SympathyGraph::node() const { return juce::jlimit(SMALL_NODE, NODE, NODE_SHARE * sheet().getHeight()); }

juce::Rectangle<float> SympathyGraph::inputBadge() const
{
	const auto middle = sheet().getCentre();
	const float space = std::abs(centreOf(0).x - middle.x);
	const float width = sheet().getHeight() < 120.0f || space < 132.0f ? 38.0f : 94.0f;
	return juce::Rectangle<float>(width, 26.0f).withCentre(middle);
}

juce::Point<float> SympathyGraph::labelAt(int a, int b) const
{
	const auto p = centreOf(juce::jmin(a, b)), q = centreOf(juce::jmax(a, b));
	// Threads that cross are written away from the crossing.
	if (input >= 0)
	{
		const auto badge = inputBadge();
		const float offset = juce::jmax(badge.getWidth() * 0.5f + 20.0f, std::abs(p.x - q.x) * 0.5f);
		return {q.x + std::copysign(offset, p.x - q.x), q.y + std::copysign(juce::jmax(10.0f, std::abs(p.y - q.y) * 0.5f), p.y - q.y)};
	}
	const bool side = std::abs(p.x - q.x) < 2.0f || std::abs(p.y - q.y) < 2.0f;
	return p + (q - p) * (side ? 0.5f : 0.3f);
}

int SympathyGraph::threadAt(juce::Point<float> position) const
{
	int nearest = -1;
	float best = HOLD;
	for (std::size_t i = 0; i < threads.size(); ++i)
	{
		juce::Point<float> on;
		const auto a = centreOf(threads[i].from), b = centreOf(threads[i].to);
		float d = juce::Line<float>(a, b).getDistanceFromPoint(position, on);
		if (labelAt(threads[i].from, threads[i].to).getDistanceFrom(position) < HOLD)
			d = 0.0f;
		if (d < best)
		{
			best = d;
			nearest = static_cast<int>(i);
		}
	}
	return nearest;
}

void SympathyGraph::frame(double)
{
	bool changed = ui.processor.inputNames().changed(labels);
	if (changed)
	{
		for (int i = 0; i < instrument::input::COUNT; ++i)
			group.changeItemText(i + 2, ui.processor.inputNames().label(instrument::place::FIRST_INPUT + i));
		group.setSelectedId(input < 0 ? 1 : input - instrument::place::FIRST_INPUT + 2, juce::dontSendNotification);
	}
	for (auto &t : threads)
		changed |= std::abs(std::exchange(t.shown, t.parameter->getValue()) - t.parameter->getValue()) > 1e-4f;
	if (changed && isShowing())
		repaint();
}

void SympathyGraph::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	ui::drawPanelFrame(g, getLocalBounds().toFloat());
	auto title = getLocalBounds().removeFromTop(static_cast<int>(TITLE)).reduced(14, 0);
	g.setColour(juce::Colour(p.gold));
	g.setFont(juce::FontOptions(17.0f, juce::Font::bold));
	g.drawText("Sympathy", title, juce::Justification::centredLeft);
	g.setFont(juce::FontOptions(ui::Typography{}.regular));
	const juce::Colour thread(p.gold);
	for (std::size_t i = 0; i < threads.size(); ++i)
	{
		const auto &t = threads[i];
		const float value = t.parameter->getValue();
		const bool lit = static_cast<int>(i) == hovered || static_cast<int>(i) == pulled;
		g.setColour(thread.withAlpha(lit ? 1.0f : 0.3f + 0.6f * value));
		g.fillPath(BrushStroke::line(centreOf(t.from), centreOf(t.to), 1.0f + 7.0f * value));
	}
	for (const auto &t : threads)
	{
		const auto at = juce::Rectangle<float>(36.0f, 20.0f).withCentre(labelAt(t.from, t.to));
		g.setColour(juce::Colour(p.charcoal));
		g.fillRoundedRectangle(at, 8.0f);
		g.setColour(juce::Colour(p.warmWhite));
		g.drawText(juce::String(juce::roundToInt(100.0f * t.parameter->getValue())), at, juce::Justification::centred);
	}
	if (input >= 0)
	{
		const auto box = inputBadge();
		g.setColour(ui::moduleColour(input));
		g.fillRoundedRectangle(box, 8.0f);
		g.setColour(juce::Colour(p.obsidian));
		const auto text = box.getWidth() < 94.0f ? "In " + juce::String(input - instrument::place::FIRST_INPUT + 1) : ui.processor.inputNames().label(input);
		g.drawFittedText(text, box.toNearestInt().reduced(3, 0), juce::Justification::centred, 1);
	}
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
	{
		g.setColour(ui::moduleColour(m));
		g.fillPath(BrushStroke::drop(centreOf(m), node(), m));
		g.setColour(juce::Colour(p.obsidian));
		g.setFont(juce::FontOptions(16.0f, juce::Font::bold));
		g.drawText(juce::String(instrument::MODULE_NAMES[m]).substring(0, 1), juce::Rectangle<float>(2.0f * node(), 2.0f * node()).withCentre(centreOf(m)), juce::Justification::centred);
	}
}

void SympathyGraph::mouseMove(const juce::MouseEvent &e)
{
	const int now = threadAt(e.position);
	if (std::exchange(hovered, now) == now)
		return;
	setTooltip(now < 0 ? juce::String() : juce::String(instrument::MODULE_NAMES[threads[static_cast<std::size_t>(now)].from]) + " and " +
		ui.processor.inputNames().label(threads[static_cast<std::size_t>(now)].to) + ": a drag up or down ties them, a double-click frees them.");
	setMouseCursor(now < 0 ? juce::MouseCursor::NormalCursor : juce::MouseCursor::UpDownResizeCursor);
	repaint();
}

void SympathyGraph::mouseDown(const juce::MouseEvent &e)
{
	const int thread = threadAt(e.position);
	if (thread < 0)
		return;
	if (e.mods.isPopupMenu())
	{
		if (ui.learn)
			ui.learn(threads[static_cast<std::size_t>(thread)].id, this);
		return;
	}
	pulled = thread;
	from = threads[static_cast<std::size_t>(thread)].parameter->getValue();
	threads[static_cast<std::size_t>(thread)].parameter->beginChangeGesture();
}

void SympathyGraph::mouseDrag(const juce::MouseEvent &e)
{
	if (pulled >= 0)
		threads[static_cast<std::size_t>(pulled)].parameter->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, from - static_cast<float>(e.getDistanceFromDragStartY()) / TRAVEL));
}

void SympathyGraph::mouseUp(const juce::MouseEvent &)
{
	if (pulled >= 0)
		threads[static_cast<std::size_t>(std::exchange(pulled, -1))].parameter->endChangeGesture();
}

void SympathyGraph::mouseDoubleClick(const juce::MouseEvent &e)
{
	const int thread = threadAt(e.position);
	if (thread < 0)
		return;
	auto &parameter = *threads[static_cast<std::size_t>(thread)].parameter;
	parameter.beginChangeGesture();
	parameter.setValueNotifyingHost(parameter.convertTo0to1(ui.processor.knobRests().of(parameter.getParameterID().toStdString())));
	parameter.endChangeGesture();
}
