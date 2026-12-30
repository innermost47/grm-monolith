// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/rolls/StringsRoll.h"
#include <cmath>
#include <numeric>
#include "PluginProcessor.h"
#include "core/modules/ParameterRegistry.h"
#include "core/tuning/Tuning.h"
#include "models/window/ui.hpp"
#include "widgets/bodies/Swing.h"

namespace courses = instrument::courses;

namespace
{
	constexpr float NAMES = 64.0f, RULER = 22.0f, SIDE = 26.0f, FOOT = 24.0f; // px around the cycle
	constexpr float SMALLEST = 5.0f, LARGEST = 17.0f, REACH = 8.0f; // px, a drop
	constexpr float FORCE_TRAVEL = 110.0f;						  // px, from no force to all of it
	constexpr double SPARE = 1.12, TICK = 0.5;					  // of the cycle seen, s between two marks
	constexpr float THREAD = 1.2f, GLOW = 9.0f;					  // px of a string at rest, more when it is loudest
}

StringsRoll::StringsRoll(UiContext &context) : ui(context), preview(context)
{
	setName("Strings roll");
	ui.frames.add(this);
}

StringsRoll::~StringsRoll() { ui.frames.remove(this); }

void StringsRoll::show(int m)
{
	module = m;
	preview.playOn(module);
	held = NONE;
	level = {};
	now = read();
	shownLength = SPARE * length();
	repaint();
}

juce::RangedAudioParameter *StringsRoll::parameter(const char *id, int stroke) const
{
	return ui.state.getParameter(juce::String(instrument::ParameterRegistry::modulePrefix(module)) + id + juce::String(stroke + 1));
}

StringsRoll::Cycle StringsRoll::read() const
{
	Cycle cycle;
	for (int k = 0; k < STRINGS; ++k)
	{
		const auto of = [&](const char *id) { const auto &p = *parameter(id, k); return p.convertFrom0to1(p.getValue()); };
		cycle.gaps[static_cast<std::size_t>(k)] = of(courses::TANPURA_GAP_ID);
		cycle.touch[static_cast<std::size_t>(k)] = of(courses::TANPURA_TOUCH_ID);
	}
	return cycle;
}

void StringsRoll::write(const Cycle &wanted)
{
	for (int k = 0; k < STRINGS; ++k)
	{
		const auto to = [&](const char *id, float value)
		{
			auto &p = *parameter(id, k);
			if (const float share = p.convertTo0to1(value); share != p.getValue())
				p.setValueNotifyingHost(share);
		};
		to(courses::TANPURA_GAP_ID, wanted.gaps[static_cast<std::size_t>(k)]);
		to(courses::TANPURA_TOUCH_ID, wanted.touch[static_cast<std::size_t>(k)]);
	}
	now = read();
	repaint();
}

double StringsRoll::length() const { return std::accumulate(now.gaps.begin(), now.gaps.end(), 0.0); }
double StringsRoll::momentOf(int stroke) const { return std::accumulate(now.gaps.begin(), now.gaps.begin() + stroke, 0.0); }

juce::Rectangle<float> StringsRoll::plot() const { return getLocalBounds().toFloat().withTrimmedLeft(NAMES).withTrimmedRight(SIDE).withTrimmedTop(RULER).withTrimmedBottom(FOOT); }
float StringsRoll::x(double seconds) const { return plot().getX() + LARGEST + static_cast<float>(seconds / shownLength) * (plot().getWidth() - LARGEST); }
float StringsRoll::line(int stroke) const { return plot().getBottom() - plot().getHeight() * (static_cast<float>(courses::TANPURA_ORDER[stroke]) + 0.5f) / STRINGS; }
float StringsRoll::radius(int stroke) const { return SMALLEST + (LARGEST - SMALLEST) * now.touch[static_cast<std::size_t>(stroke)]; }
juce::Point<float> StringsRoll::dropAt(int stroke) const { return {x(momentOf(stroke)), line(stroke)}; }

int StringsRoll::under(juce::Point<float> position) const
{
	for (int k = 0; k < STRINGS; ++k)
		if (dropAt(k).getDistanceFrom(position) <= radius(k) + REACH)
			return k;
	return std::abs(position.x - endX()) <= REACH ? END : NONE;
}

void StringsRoll::frame(double elapsed)
{
	if (!isVisible() || module < 0)
		return;
	bool moved = false;
	if (held == NONE)
		if (const auto current = read(); !(current == now))
		{
			now = current;
			shownLength = SPARE * length();
			moved = true;
		}
	const auto &heard = ui.light[module].strings.played;
	const float peak = juce::jmax(ui.processor.getModulePeakL(module), ui.processor.getModulePeakR(module));
	for (std::size_t s = 0; s < level.size(); ++s)
	{
		const float was = level[s];
		level[s] = Swing::follow(was, peak * std::sqrt(heard[s].power), elapsed);
		moved |= level[s] != was;
	}
	if (moved)
		repaint();
}

void StringsRoll::paint(juce::Graphics &g)
{
	if (module < 0)
		return;
	const auto &p = ui::palette();
	const auto ink = ui::moduleColour(module), grey = juce::Colour(p.mediumGrey);
	const auto area = plot();
	g.setColour(juce::Colour(p.charcoalDark));
	g.fillRoundedRectangle(getLocalBounds().toFloat(), 10.0f);
	const juce::Font small{juce::FontOptions(ui::Typography{}.info)};
	g.setFont(small);
	for (int k = 0; k * TICK <= shownLength; ++k)
	{
		const float at = x(k * TICK);
		g.setColour(juce::Colour(p.steelGrey).withAlpha(k % 2 == 0 ? 0.35f : 0.15f));
		g.fillRect(at, area.getY(), 1.0f, area.getHeight());
		if (k % 2 == 0)
		{
			g.setColour(grey);
			g.drawText(juce::String(k / 2) + " s", juce::Rectangle<float>(at - 20.0f, 0.0f, 40.0f, RULER), juce::Justification::centred);
		}
	}
	const float end = endX();
	for (int k = 0; k < STRINGS; ++k)
	{
		const int course = courses::TANPURA_ORDER[k];
		const float sounds = level[static_cast<std::size_t>(course)], thick = THREAD + GLOW * sounds, y = line(k);
		g.setColour(ink.withAlpha(0.35f + 0.5f * sounds));
		g.fillRoundedRectangle(area.getX(), y - 0.5f * thick, area.getWidth(), thick, 0.5f * thick);
		g.setColour(grey.interpolatedWith(juce::Colour(p.warmWhite), sounds));
		g.drawText(juce::String(instrument::Tuning::noteName(courses::TANPURA_KEYS[course])), juce::Rectangle<float>(0.0f, y - 10.0f, NAMES - 12.0f, 20.0f), juce::Justification::centredRight);
	}
	g.setColour(juce::Colour(p.gold).withAlpha(held == END ? 1.0f : 0.7f));
	g.fillRoundedRectangle(end - 1.5f, area.getY(), 3.0f, area.getHeight(), 1.5f);
	g.drawText("again", juce::Rectangle<float>(end - 40.0f, area.getBottom(), 80.0f, FOOT), juce::Justification::centred);
	g.setFont(juce::FontOptions(ui::Typography{}.info, juce::Font::bold));
	for (int k = 0; k < STRINGS; ++k)
	{
		const float sounds = level[static_cast<std::size_t>(courses::TANPURA_ORDER[k])], r = radius(k);
		const auto drop = juce::Rectangle<float>(2.0f * r, 2.0f * r).withCentre(dropAt(k));
		g.setColour(ink.brighter(0.6f * sounds));
		g.fillEllipse(drop);
		if (k == held)
		{
			g.setColour(juce::Colour(p.warmWhite));
			g.drawEllipse(drop.expanded(2.0f), 1.5f);
		}
		g.setColour(juce::Colour(p.obsidian));
		if (r > 9.0f)
			g.drawText(juce::String(k + 1), drop, juce::Justification::centred);
	}
}

void StringsRoll::mouseDown(const juce::MouseEvent &e)
{
	held = under(e.position);
	if (held == NONE)
		return;
	before = now;
	ui.processor.edits().beginSound();
	hear(held);
	repaint();
}

void StringsRoll::hear(int stroke)
{
	if (stroke != END)
		preview.once(courses::TANPURA_KEYS[courses::TANPURA_ORDER[stroke]], now.touch[static_cast<std::size_t>(stroke)]);
}

void StringsRoll::mouseDrag(const juce::MouseEvent &e)
{
	if (held == NONE)
		return;
	const auto least = static_cast<float>(courses::TANPURA_LEAST_GAP), most = static_cast<float>(courses::TANPURA_MOST_GAP);
	const auto way = e.getOffsetFromDragStart().toFloat();
	const auto by = static_cast<float>(way.x * shownLength / (plot().getWidth() - LARGEST));
	auto wanted = before;
	if (held == END)
	{
		const float whole = std::accumulate(before.gaps.begin(), before.gaps.end(), 0.0f), slower = juce::jmax(0.1f, (whole + by) / whole);
		for (auto &gap : wanted.gaps)
			gap = juce::jlimit(least, most, gap * slower);
	}
	else
	{
		const auto k = static_cast<std::size_t>(held);
		if (k > 0) // the others stay where they are
		{
			const float both = before.gaps[k - 1] + before.gaps[k];
			wanted.gaps[k - 1] = juce::jlimit(juce::jmax(least, both - most), juce::jmin(most, both - least), before.gaps[k - 1] + by);
			wanted.gaps[k] = both - wanted.gaps[k - 1];
		}
		wanted.touch[k] = juce::jlimit(0.0f, 1.0f, before.touch[k] - way.y / FORCE_TRAVEL);
	}
	write(wanted);
}

void StringsRoll::mouseUp(const juce::MouseEvent &)
{
	const int left = std::exchange(held, NONE);
	if (left == NONE)
		return;
	ui.processor.edits().endSound();
	if (left != END && now.touch != before.touch)
		hear(left);
	shownLength = SPARE * length();
	repaint();
}

void StringsRoll::mouseDoubleClick(const juce::MouseEvent &e)
{
	const int k = under(e.position);
	if (k == NONE)
		return;
	auto wanted = now;
	for (int i = 0; i < STRINGS; ++i)
	{
		const auto s = static_cast<std::size_t>(i);
		if (k == END)
			wanted.gaps[s] = static_cast<float>(courses::TANPURA_GAPS[i]);
		else if (k == i)
			wanted.touch[s] = courses::TANPURA_TOUCH;
	}
	ui.processor.edits().changeSound([&] { write(wanted); });
	shownLength = SPARE * length();
}

void StringsRoll::mouseMove(const juce::MouseEvent &e)
{
	const int k = under(e.position);
	setMouseCursor(k == NONE ? juce::MouseCursor::NormalCursor : k == END || k == 0 ? (k == 0 ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::LeftRightResizeCursor) : juce::MouseCursor::DraggingHandCursor);
	setTooltip(k == END ? juce::String("The whole cycle: ") + juce::String(length(), 2) + " s. Pulled, it goes slower or faster. Double-click: the cycle of a real tanpura."
			   : k == NONE ? juce::String()
						   : juce::String(k == 0 ? "Up or down: its force. The cycle starts with it." : "Along the string: its moment. Up or down: its force. Double-click: the usual force."));
}
