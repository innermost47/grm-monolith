// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/bodies/BodyView.h"
#include "PluginProcessor.h"
#include "core/modules/ModuleControls.h"
#include "core/modules/ParameterRegistry.h"
#include "core/tuning/Tuning.h"
#include "models/bodies/ModuleGeom.hpp"
#include "models/window/ui.hpp"
#include "style/BodySketch.h"
#include "style/TextWidth.h"

namespace
{
	constexpr float HANDLE = 9.0f, REACH = 16.0f; // px: its diameter, and how near the mouse takes it
	constexpr float MARK = 14.0f; // px, the ring where a hand would play
	constexpr float FOOT = 24.0f; // px under the drawing, for the note and the breath
	constexpr float HELD_FROM = 60.0f; // px of height: smaller, a body is only looked at
	constexpr int SIDE = 12, ARC = 28; // px
	juce::Font footFont() { return juce::FontOptions(ui::Typography{}.regular); }
}

BodyView::BodyView(UiContext &context, int m) : ui(context), module(m), prefix(instrument::ParameterRegistry::modulePrefix(m)), motion(context, m)
{
	setName(prefix + "body");
	ui.frames.add(this);
}

BodyView::~BodyView() { ui.frames.remove(this); }

void BodyView::setGround(int headHeight, float cornerRadius, bool footToo)
{
	head = headHeight;
	corner = cornerRadius;
	roundFoot = footToo;
}

juce::RangedAudioParameter *BodyView::parameterOf(const std::string &suffix) const { return suffix.empty() ? nullptr : ui.state.getParameter(prefix + juce::String(suffix)); }

juce::Rectangle<float> BodyView::drawing() const { return getLocalBounds().withTrimmedTop(head).withTrimmedLeft(side).toFloat().reduced(6.0f, 2.0f).withTrimmedBottom(FOOT * 0.5f); }

juce::String BodyView::noteText() const
{
	// What sounds, not the key: a tube, a drum or a long string answers a key at its own pitch.
	const float hz = ui.light[module].fundamental;
	return hz <= 0.0f ? juce::String() : juce::String(instrument::Tuning::noteName(juce::roundToInt(instrument::Tuning::noteOf(hz)))) + ", " + juce::String(juce::roundToInt(hz)) + " Hz";
}

void BodyView::frame(double elapsed)
{
	if (!isShowing())
		return;
	if (hand)
		hand->listen(ui.light[module].fundamental);
	const bool moved = motion.advance(elapsed), renamed = std::exchange(note, noteText()) != note;
	if (moved || renamed)
		repaint();
}

void BodyView::paint(juce::Graphics &g)
{
	const auto area = drawing();
	const BodySketch sketch(motion.pose(), area);
	juce::Path ground;
	ground.addRoundedRectangle(0.0f, 0.0f, static_cast<float>(getWidth()), static_cast<float>(getHeight()), corner, corner, true, true, roundFoot, roundFoot);
	motion.paintGround(g, ground);
	sketch.paint(g);
	handles = area.getHeight() >= HELD_FROM && hand == nullptr ? sketch.getHandles() : std::vector<ui::BodyHandle>();
	lines = struck() ? sketch.getLines() : std::vector<ui::TouchLine>();
	placed = sketch.placed();
	const auto &p = ui::palette();
	for (int i = 0; i < static_cast<int>(handles.size()); ++i)
	{
		const auto spot = juce::Rectangle<float>(HANDLE, HANDLE).expanded(i == hovered || i == pulled ? 2.0f : 0.0f).withCentre(handles[static_cast<std::size_t>(i)].at.transformedBy(placed));
		g.setColour(i == hovered || i == pulled ? ui::moduleColour(module) : ui::moduleWell(module));
		g.fillEllipse(spot);
		g.setColour(juce::Colour(p.warmWhite));
		g.drawEllipse(spot, 1.6f);
	}
	if (const auto place = mark())
	{
		g.setColour(ui::moduleColour(module));
		g.drawEllipse(juce::Rectangle<float>(MARK, MARK).withCentre(*place), 2.2f);
	}
	if (static_cast<float>(getHeight() - head) < FOOT) // no room left for what is written under it
		return;
	g.setFont(footFont());
	g.setColour(juce::Colour(p.warmWhite));
	g.drawText(note, foot(), juce::Justification::centredLeft);
	if (motion.air() >= 0.0f)
		paintAir(g);
}

juce::Rectangle<int> BodyView::foot() const { return getLocalBounds().removeFromBottom(static_cast<int>(FOOT)).reduced(SIDE, 0).withTrimmedRight(taken); }
juce::String BodyView::airText() const { return motion.inhaling() ? "Breathing in" : motion.blowing() ? "Blowing" : "At rest"; }

juce::Rectangle<int> BodyView::airBounds() const
{
	const auto font = footFont();
	const int words = ui::textWidth(font, "Breathing in") + 6, note = ui::textWidth(font, noteText()) + SIDE; // the same room for both words
	const int free = foot().getWidth() - note - ARC;
	return foot().removeFromRight(ARC + (free >= words ? words : 0)); // the arc says it alone where there is no room
}

void BodyView::paintAir(juce::Graphics &g) const
{
	const auto &p = ui::palette();
	const float air = motion.air();
	const bool inhaling = motion.inhaling();
	auto words = airBounds();
	const auto arc = words.removeFromRight(ARC).toFloat().withSizeKeepingCentre(22.0f, 22.0f);
	juce::Path whole, full;
	constexpr float FROM = -2.2f, TO = 2.2f;
	whole.addCentredArc(arc.getCentreX(), arc.getCentreY(), 10.0f, 10.0f, 0.0f, FROM, TO, true);
	full.addCentredArc(arc.getCentreX(), arc.getCentreY(), 10.0f, 10.0f, 0.0f, FROM, FROM + (TO - FROM) * juce::jlimit(0.0f, 1.0f, air), true);
	g.setColour(juce::Colour(p.darkGrey));
	g.strokePath(whole, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
	g.setColour(inhaling ? juce::Colour(p.warmWhite) : ui::moduleInk(module));
	g.strokePath(full, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
	g.drawText(airText(), words.withTrimmedRight(6), juce::Justification::centredRight);
}

int BodyView::handleAt(juce::Point<float> position) const
{
	int nearest = -1;
	float best = REACH;
	for (std::size_t i = 0; i < handles.size(); ++i)
		if (const float d = handles[i].at.transformedBy(placed).getDistanceFrom(position); d < best)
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
			return h.at.transformedBy(placed);
	return std::nullopt;
}

void BodyView::setPlayed(bool byHand)
{
	if (byHand == (hand != nullptr))
		return;
	hand = byHand ? std::make_unique<DrawingHand>(ui, module) : nullptr;
	pointed.reset();
	hovered = pulled = -1;
	setMouseCursor(byHand ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
	setTooltip(byHand ? "A click sounds it where it is touched; a hand drawn across the strings sounds each of them." : juce::String());
	repaint();
}

bool BodyView::struck() const
{
	const auto choice = [this](const char *suffix) { return juce::roundToInt(ui.state.getRawParameterValue(prefix + suffix)->load()); };
	instrument::ControlContext context{choice("geom"), choice("exciter"), choice("keytrack") != 0};
	context.jingles = choice("jingles");
	return instrument::ModuleControls::view("pos", context).heard;
}

std::vector<ui::TouchLine> BodyView::getLines() const
{
	auto all = lines;
	for (auto &line : all)
	{
		line.from = line.from.transformedBy(placed);
		line.to = line.to.transformedBy(placed);
	}
	return all;
}

std::optional<juce::Point<float>> BodyView::mark() const
{
	if (hand == nullptr || !pointed)
		return std::nullopt;
	const auto here = getLines();
	const int line = hand->nearest(here, *pointed);
	return line < 0 ? std::nullopt : std::optional(here[static_cast<std::size_t>(line)].nearestTo(*pointed));
}

void BodyView::point(std::optional<juce::Point<float>> place)
{
	const auto refresh = [this]
	{
		if (const auto at = mark())
			repaint(juce::Rectangle<float>(MARK, MARK).expanded(3.0f).withCentre(*at).getSmallestIntegerContainer());
	};
	refresh();
	pointed = place;
	refresh();
}

void BodyView::mouseMove(const juce::MouseEvent &e)
{
	if (hand)
		return point(e.position);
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
	point(std::nullopt);
	if (std::exchange(hovered, -1) != -1)
		repaint();
}

void BodyView::mouseDown(const juce::MouseEvent &e)
{
	if (hand)
	{
		point(e.position);
		if (!e.mods.isPopupMenu() && motion.pose().geom != instrument::GEOM_OFF)
			hand->touch(getLines(), e.position);
		return;
	}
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
	if (hand)
	{
		point(e.position);
		if (!e.mods.isPopupMenu() && motion.pose().geom != instrument::GEOM_OFF)
			hand->sweep(getLines(), e.position);
		return;
	}
	if (pulled < 0 || pulled >= static_cast<int>(handles.size()))
		return;
	const auto h = handles[static_cast<std::size_t>(pulled)];
	const float scale = juce::jmax(0.01f, placed.getScaleFactor());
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
	if (hand)
		return hand->leave();
	if (pulled < 0 || pulled >= static_cast<int>(handles.size()))
		return;
	const auto h = handles[static_cast<std::size_t>(std::exchange(pulled, -1))];
	for (const auto &suffix : {h.across, h.along})
		if (auto *parameter = parameterOf(suffix))
			parameter->endChangeGesture();
	repaint();
}
