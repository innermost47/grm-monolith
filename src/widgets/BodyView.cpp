// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "BodyView.h"
#include <cmath>
#include "../PluginProcessor.h"
#include "../core/ModuleControls.h"
#include "../core/ModulePower.hpp"
#include "../core/MouthConstants.hpp"
#include "../core/ParameterRegistry.h"
#include "../core/Tuning.h"
#include "../models/ExciterType.hpp"
#include "../models/ui.hpp"
#include "../style/BodySketch.h"

namespace
{
	constexpr float HANDLE = 9.0f, REACH = 16.0f; // px: its diameter, and how near the mouse takes it
	constexpr double FRAME = 1.0 / 60.0;
	constexpr float FLOOR_DB = -54.0f, SETTLES = 5.0f; // 1/s, how fast the drawing calms down
	constexpr float FOOT = 24.0f;					   // px under the drawing, for the note and the breath
}

BodyView::BodyView(UiContext &context, int m) : ui(context), module(m), prefix(instrument::ParameterRegistry::modulePrefix(m))
{
	setName(prefix + "body");
	ui.frames.add(this);
}

BodyView::~BodyView() { ui.frames.remove(this); }

juce::RangedAudioParameter *BodyView::parameterOf(const std::string &suffix) const { return suffix.empty() ? nullptr : ui.state.getParameter(prefix + juce::String(suffix)); }

float BodyView::share(const char *suffix) const
{
	const auto *parameter = ui.state.getParameter(prefix + suffix);
	return juce::jlimit(0.0f, 1.0f, parameter->getValue() + ui.gestures.amount(prefix + suffix).value_or(0.0f));
}

ui::BodyPose BodyView::pose() const
{
	ui::BodyPose p;
	const auto choice = [this](const char *suffix) { return ui.state.getRawParameterValue(prefix + suffix)->load(); };
	p.geom = instrument::power::soundingBody(choice(instrument::power::ID), juce::roundToInt(choice("geom")));
	p.material = juce::roundToInt(choice("material"));
	p.size = share("size");
	p.thickness = share("thickness");
	p.tension = share("tension");
	p.shape = share("shape");
	p.strike = share("pos");
	p.listen = share("pickup");
	for (std::size_t i = 0; i < p.organs.size(); ++i)
		p.organs[i] = share(instrument::mouth::ORGANS[i].id);
	p.energy = energy;
	p.time = time;
	p.struck = instrument::isImpulsive(juce::roundToInt(choice("exciter")));
	p.colour = ui::moduleColour(module);
	return p;
}

juce::Rectangle<float> BodyView::drawing() const { return getLocalBounds().toFloat().reduced(6.0f, 2.0f).withTrimmedBottom(FOOT * 0.5f); }

juce::String BodyView::noteText() const
{
	for (int voice = 0; voice < instrument::RENDER_VOICES; ++voice)
		if (const float key = ui.processor.roomNote(module, voice); key >= 0.0f)
			return juce::String(instrument::Tuning::noteName(juce::roundToInt(key))) + ", " + juce::String(juce::roundToInt(instrument::Tuning::noteFrequency(key))) + " Hz";
	return {};
}

void BodyView::frame(double elapsed)
{
	waited += elapsed;
	if (!isShowing() || waited < FRAME)
		return;
	const auto step = static_cast<float>(waited);
	time += waited;
	waited = 0.0;
	const float peak = juce::jmax(ui.processor.getModulePeakL(module), ui.processor.getModulePeakR(module));
	const float heard = juce::jlimit(0.0f, 1.0f, 1.0f - juce::Decibels::gainToDecibels(peak, FLOOR_DB) / FLOOR_DB);
	const float before = energy;
	energy = juce::jmax(heard, energy * std::exp(-SETTLES * step));
	if (energy < 0.004f)
		energy = 0.0f;
	const auto breath = ui.processor.breath(module);
	const auto now = pose();
	std::vector<float> seen{static_cast<float>(now.geom), static_cast<float>(now.material), now.size, now.thickness, now.tension, now.shape, now.strike, now.listen};
	seen.insert(seen.end(), now.organs.begin(), now.organs.end());
	const auto text = noteText();
	const bool breathes = std::abs(breath.air - air) > 0.003f || breath.inhaling != inhaling;
	if (energy == 0.0f && before == 0.0f && seen == shown && text == note && !breathes)
		return;
	shown = std::move(seen);
	air = breath.air;
	inhaling = breath.inhaling;
	note = text;
	repaint();
}

void BodyView::paint(juce::Graphics &g)
{
	const BodySketch sketch(pose());
	const auto area = drawing();
	sketch.paint(g, area);
	handles = sketch.getHandles();
	const auto place = BodySketch::placedIn(area);
	const auto &p = ui::palette();
	for (int i = 0; i < static_cast<int>(handles.size()); ++i)
	{
		const auto spot = juce::Rectangle<float>(HANDLE, HANDLE).expanded(i == hovered || i == pulled ? 2.0f : 0.0f).withCentre(handles[static_cast<std::size_t>(i)].at.transformedBy(place));
		g.setColour(i == hovered || i == pulled ? ui::moduleColour(module) : ui::moduleWell(module));
		g.fillEllipse(spot);
		g.setColour(juce::Colour(p.warmWhite));
		g.drawEllipse(spot, 1.6f);
	}
	auto foot = getLocalBounds().removeFromBottom(static_cast<int>(FOOT)).reduced(12, 0);
	g.setFont(juce::FontOptions(ui::Typography{}.regular));
	g.setColour(juce::Colour(p.warmWhite));
	g.drawText(note, foot, juce::Justification::centredLeft);
	if (air < 0.0f)
		return;
	auto arc = foot.removeFromRight(28).toFloat().withSizeKeepingCentre(22.0f, 22.0f);
	juce::Path whole, full;
	constexpr float FROM = -2.2f, TO = 2.2f;
	whole.addCentredArc(arc.getCentreX(), arc.getCentreY(), 10.0f, 10.0f, 0.0f, FROM, TO, true);
	full.addCentredArc(arc.getCentreX(), arc.getCentreY(), 10.0f, 10.0f, 0.0f, FROM, FROM + (TO - FROM) * juce::jlimit(0.0f, 1.0f, air), true);
	g.setColour(juce::Colour(p.darkGrey));
	g.strokePath(whole, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
	g.setColour(inhaling ? juce::Colour(p.warmWhite) : ui::moduleInk(module));
	g.strokePath(full, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
	g.drawText(inhaling ? "Breathing in" : "Blowing", foot.withTrimmedRight(6), juce::Justification::centredRight);
}

int BodyView::handleAt(juce::Point<float> position) const
{
	const auto place = BodySketch::placedIn(drawing());
	int nearest = -1;
	float best = REACH;
	for (std::size_t i = 0; i < handles.size(); ++i)
		if (const float d = handles[i].at.transformedBy(place).getDistanceFrom(position); d < best)
		{
			best = d;
			nearest = static_cast<int>(i);
		}
	return nearest;
}

std::optional<juce::Point<float>> BodyView::handleOf(const juce::String &suffix) const
{
	for (const auto &h : handles)
		if (suffix == juce::String(h.across) || suffix == juce::String(h.along))
			return h.at.transformedBy(BodySketch::placedIn(drawing()));
	return std::nullopt;
}

void BodyView::mouseMove(const juce::MouseEvent &e)
{
	const int now = handleAt(e.position);
	if (std::exchange(hovered, now) == now)
		return;
	setMouseCursor(now >= 0 ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor);
	juce::StringArray names;
	if (now >= 0)
	{
		const auto &h = handles[static_cast<std::size_t>(now)];
		const auto choice = [this](const char *suffix) { return juce::roundToInt(ui.state.getRawParameterValue(prefix + suffix)->load()); };
		for (const auto &suffix : {h.across, h.along})
			if (!suffix.empty())
				names.add(instrument::ModuleControls::view(suffix, {choice("geom"), choice("exciter"), choice("keytrack") != 0}).label);
	}
	setTooltip(names.isEmpty() ? juce::String() : "Pull: " + names.joinIntoString(", "));
	repaint();
}

void BodyView::mouseExit(const juce::MouseEvent &)
{
	if (std::exchange(hovered, -1) != -1)
		repaint();
}

void BodyView::mouseDown(const juce::MouseEvent &e)
{
	pulled = handleAt(e.position);
	if (pulled < 0)
		return;
	const auto &h = handles[static_cast<std::size_t>(pulled)];
	auto *across = parameterOf(h.across), *along = parameterOf(h.along);
	if (e.mods.isPopupMenu())
	{
		if (ui.learn)
			ui.learn(prefix + juce::String(h.across.empty() ? h.along : h.across), this);
		pulled = -1;
		return;
	}
	for (auto *parameter : {across, along})
		if (parameter != nullptr)
			parameter->beginChangeGesture();
	acrossFrom = across != nullptr ? across->getValue() : 0.0f;
	alongFrom = along != nullptr ? along->getValue() : 0.0f;
}

void BodyView::mouseDrag(const juce::MouseEvent &e)
{
	if (pulled < 0 || pulled >= static_cast<int>(handles.size()))
		return;
	const auto h = handles[static_cast<std::size_t>(pulled)];
	const float scale = juce::jmax(0.01f, BodySketch::placedIn(drawing()).getScaleFactor());
	const auto way = e.getOffsetFromDragStart().toFloat() / scale;
	const auto turn = [this](const std::string &suffix, float value)
	{
		if (auto *parameter = parameterOf(suffix))
			parameter->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, value));
	};
	turn(h.across, acrossFrom + way.x / h.acrossSpan);
	turn(h.along, alongFrom + way.y / h.alongSpan);
}

void BodyView::mouseUp(const juce::MouseEvent &)
{
	if (pulled < 0 || pulled >= static_cast<int>(handles.size()))
		return;
	const auto h = handles[static_cast<std::size_t>(std::exchange(pulled, -1))];
	for (const auto &suffix : {h.across, h.along})
		if (auto *parameter = parameterOf(suffix))
			parameter->endChangeGesture();
	repaint();
}
