// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/rolls/phrase/PhraseCurve.h"
#include <cmath>
#include "core/gestures/GestureTargets.h"
#include "core/rolls/PhraseEdit.h"
#include "models/window/ui.hpp"
#include "style/MenuPlace.h"
#include "widgets/sequencer/ClipKeys.h"
#include "widgets/rolls/phrase/PhrasePainter.h"

using instrument::Phrase;
using instrument::PhraseEdit;
using Touched = PhraseSheet::Touched;

namespace
{
	constexpr float LABEL = 13.0f; // px
	constexpr float POINT_RADIUS = 2.6f, BEND_PIXELS = 60.0f; // for a full bend
	enum MenuItem { Remove = 1, Straighten, Cut, Copy, Paste, Duplicate, SelectAll };
}

PhraseCurve::PhraseCurve(PhraseSheet &shared, Place where) : PhraseBoard(shared), place(where) { show(target); }

void PhraseCurve::takeHand()
{
	// On a track only the compact view selector changes the saved lane.
	sheet.hand = target;
	if (place == Place::Rack)
		sheet.setLane(target);
}

void PhraseCurve::show(int which)
{
	selected.reset();
	target = which;
	setName("Phrase curve " + juce::String(target));
	repaint();
}

void PhraseCurve::setFlat(bool on)
{
	flat = on;
	setInterceptsMouseClicks(!on, !on);
}

void PhraseCurve::follow()
{
	if (withNotes)
		frame.fitNotes(sheet.drawn().notes);
	if (selected && (sheet.hand != target || std::find(curve().begin(), curve().end(), *selected) == curve().end()))
		selected.reset();
	PhraseBoard::follow();
}

// Lighter from one register to the next, and a line where nothing is asked of the player.
void PhraseCurve::paintLevels(juce::Graphics &g) const
{
	if (!levels || flat)
		return;
	const auto &palette = ui::palette();
	g.setFont(juce::FontOptions(ui::Typography{}.small));
	float ceiling = frame.area.getY(); // names do not lie on each other when there is little room: what is above comes first
	const auto known = levels(target);
	for (auto next = known.rbegin(); next != known.rend(); ++next)
	{
		const auto &level = *next;
		const float y = frame.y(level.travel);
		if (level.rest)
		{
			constexpr float DASHES[] = {4.0f, 4.0f};
			g.setColour(juce::Colour(palette.coolGrey).withAlpha(0.6f));
			g.drawDashedLine({frame.area.getX(), y, frame.area.getRight(), y}, DASHES, 2, 1.0f);
		}
		else
		{
			g.setColour(sheet.ink().withAlpha(0.10f));
			g.fillRect(frame.area.withBottom(y));
			g.setColour(sheet.ink().withAlpha(0.45f));
			g.fillRect(frame.area.getX(), y - 0.5f, frame.area.getWidth(), 1.0f);
		}
		if (y - ceiling < LABEL)
			continue;
		ceiling = y;
		g.setColour(juce::Colour(palette.mediumGrey));
		g.drawText(level.name, frame.area.withBottom(y - 1.0f).removeFromBottom(LABEL).reduced(6.0f, 0.0f), juce::Justification::bottomLeft);
	}
}

void PhraseCurve::paintUnder(juce::Graphics &g)
{
	paintLevels(g);
	if (withNotes)
		PhrasePainter::notes(g, frame, sheet.drawn(), sheet.getVoice(), sheet.ink().withMultipliedAlpha(0.3f), false);
}

bool PhraseCurve::isSwitch() const { return instrument::GestureTargets::isSwitch(target); }

void PhraseCurve::paintBoard(juce::Graphics &g)
{
	const auto &palette = ui::palette();
	const auto &p = sheet.drawn();
	g.setColour(juce::Colour(palette.obsidian));
	g.fillRect(getLocalBounds().removeFromTop(1));
	if (flat)
		return PhrasePainter::curve(g, frame, p, target, sheet.ink().withAlpha(0.75f), 1.0f, false);
	if (p.curve(target).empty())
	{
		g.setColour(juce::Colour(palette.mediumGrey));
		g.setFont(juce::FontOptions(ui::Typography{}.regular));
		if (!displaysLock())
			g.drawText("Its movement is drawn here", plotArea(), juce::Justification::centred);
		return;
	}
	PhrasePainter::curve(g, frame, p, target, sheet.ink().brighter(0.2f), 1.8f, true);
	for (const auto &point : p.curve(target))
		if (point.time >= frame.start && point.time <= frame.end)
		{
			const bool taken = selected == point || inSelection(point.time);
			const float diameter = (taken ? 3.0f : 2.0f) * POINT_RADIUS;
			g.setColour(juce::Colour(taken ? palette.gold : palette.warmWhite).withAlpha(0.85f));
			g.fillEllipse(juce::Rectangle<float>(diameter, diameter).withCentre({frame.x(point.time), frame.y(point.value)}));
		}
}

juce::String PhraseCurve::describe(juce::Point<float> position) const
{
	return value ? value(target, isSwitch() ? std::round(frame.travel(position.y)) : frame.travel(position.y)) : juce::String();
}

std::optional<std::size_t> PhraseCurve::pointAt(juce::Point<float> position) const
{
	std::optional<std::size_t> nearest;
	float best = 1.5f * REACH;
	for (std::size_t i = 0; i < curve().size(); ++i)
		if (const float d = position.getDistanceFrom({frame.x(curve()[i].time), frame.y(curve()[i].value)}); d <= best)
		{
			best = d;
			nearest = i;
		}
	return nearest;
}

std::optional<std::size_t> PhraseCurve::segmentAt(juce::Point<float> position) const
{
	const double t = frame.time(position.x);
	const auto next = std::upper_bound(curve().begin(), curve().end(), t, [](double time, const auto &p) { return time < p.time; });
	if (isSwitch() || next == curve().begin() || next == curve().end())
		return {};
	return static_cast<std::size_t>(next - curve().begin()) - 1;
}

PhraseCurve::Drag PhraseCurve::dragAt(const juce::MouseEvent &e) const
{
	if (e.mods.isMiddleButtonDown())
		return Drag::Pan;
	if (e.mods.isShiftDown())
		return Drag::Stretch;
	if (sheet.isLocked(target))
		return Drag::None;
	if (!e.mods.isCommandDown() && pointAt(e.position))
		return Drag::Point;
	if (e.mods.isAltDown())
		return segmentAt(e.position) ? Drag::Bend : Drag::None;
	return Drag::Draw;
}

void PhraseCurve::mouseDown(const juce::MouseEvent &e)
{
	grabKeyboardFocus();
	takeHand();
	if (e.mods.isPopupMenu())
		return showMenu(e.position);
	grab = e.position;
	grabTime = frame.time(e.position.x);
	before = sheet.phrase();
	drag = dragAt(e);
	selected.reset();
	group = {};
	switch (drag)
	{
	case Drag::Pan: return beginPan(e);
	case Drag::Stretch: return sheet.select(0.0, 0.0);
	case Drag::Point:
		grabbed = *pointAt(e.position);
		if (inSelection(curve()[grabbed].time))
			group = sheet.stretch();
		else
		{
			sheet.select(0.0, 0.0);
			selected = curve()[grabbed];
		}
		repaint();
		break;
	case Drag::Bend: grabbed = *segmentAt(e.position); break;
	case Drag::Draw: sheet.select(0.0, 0.0); break;
	case Drag::None: return;
	}
	sheet.begin();
	editing = true;
	if (drag == Drag::Draw)
	{
		stroke.clear();
		drawTo(e.position);
	}
}

void PhraseCurve::drawTo(juce::Point<float> position)
{
	const double t = juce::jlimit(0.0, before.length, frame.time(position.x));
	const float travel = isSwitch() ? std::round(frame.travel(position.y)) : frame.travel(position.y);
	// Keep every part already drawn, replacing only the segment crossed since the last sample.
	const auto earlier = [](const auto &point, double time) { return point.time < time; };
	const auto later = [](double time, const auto &point) { return time < point.time; };
	if (!stroke.empty())
	{
		auto first = t > lastTime ? std::upper_bound(stroke.begin(), stroke.end(), lastTime, later) : std::lower_bound(stroke.begin(), stroke.end(), t, earlier);
		auto end = t < lastTime ? std::lower_bound(first, stroke.end(), lastTime, earlier) : std::upper_bound(first, stroke.end(), t, later);
		stroke.erase(first, end);
	}
	stroke.insert(std::lower_bound(stroke.begin(), stroke.end(), t, earlier), {t, travel});
	lastTime = t;
	auto p = before;
	auto &points = p.curve(target);
	const auto first = std::lower_bound(points.begin(), points.end(), stroke.front().time, earlier);
	const auto end = std::upper_bound(first, points.end(), stroke.back().time, later);
	const auto ink = isSwitch() ? stroke : PhraseEdit::simplify(stroke, instrument::PHRASE_STROKE_TOLERANCE);
	points.insert(points.erase(first, end), ink.begin(), ink.end());
	sheet.publish(std::move(p), Touched::Curves);
}

void PhraseCurve::mouseDrag(const juce::MouseEvent &e)
{
	const float up = grab.y - e.position.y;
	switch (drag)
	{
	case Drag::Pan: return pan(e);
	case Drag::Stretch: return sheet.select(sheet.snapped(grabTime, e.mods), sheet.snapped(frame.time(e.position.x), e.mods));
	case Drag::Draw: drawTo(e.position); break;
	case Drag::Point:
	{
		auto p = before;
		auto &points = p.curve(target);
		const bool many = group.second > group.first;
		auto first = grabbed, last = grabbed;
		if (many)
		{
			while (first > 0 && points[first - 1].time >= group.first)
				--first;
			while (last + 1 < points.size() && points[last + 1].time < group.second)
				++last;
		}
		const auto &point = points[grabbed];
		const double time = point.time + frame.time(e.position.x) - grabTime;
		const double low = first > 0 ? points[first - 1].time : 0.0;
		const double high = last + 1 < points.size() ? points[last + 1].time : p.length;
		const double by = juce::jlimit(low - points[first].time, high - points[last].time,
									   (e.mods.isAltDown() ? sheet.snapped(time, e.mods) : time) - point.time);
		for (auto i = first; i <= last; ++i)
		{
			points[i].time += by;
			points[i].value = juce::jlimit(0.0f, 1.0f, points[i].value + up / frame.area.getHeight());
			if (isSwitch())
				points[i].value = std::round(points[i].value);
		}
		if (many)
			sheet.select(group.first + by, group.second + by);
		else
			selected = point;
		sheet.publish(std::move(p), Touched::Curves);
		break;
	}
	case Drag::Bend:
	{
		auto p = before;
		auto &points = p.curve(target);
		auto &from = points[grabbed];
		from.bend = juce::jlimit(-1.0f, 1.0f, from.bend + up / BEND_PIXELS * (points[grabbed + 1].value >= from.value ? 1.0f : -1.0f));
		sheet.publish(std::move(p), Touched::Curves);
		break;
	}
	case Drag::None: return;
	}
	tell(e.position);
}

void PhraseCurve::mouseUp(const juce::MouseEvent &)
{
	drag = Drag::None;
	if (std::exchange(editing, false))
		sheet.end();
}

void PhraseCurve::run(int item, juce::Point<float> position)
{
	const auto lane = PhraseEdit::lane(target);
	const auto [from, to] = sheet.stretch();
	const double at = std::min(sheet.snapped(frame.time(position.x), {}), sheet.drawn().length);
	if (sheet.isLocked(target) && (item == Remove || item == Straighten || item == Paste || item == Duplicate))
		return;
	switch (item)
	{
	case Remove:
		if (const auto i = pointAt(position))
			sheet.confirm(true, "Delete a point", "Delete this point of the curve?", [this, point = curve()[*i]]
			{
				sheet.edit(Touched::Curves, [&](Phrase &p)
				{
					auto &points = p.curve(target);
					points.erase(std::remove(points.begin(), points.end(), point), points.end());
				});
			});
		break;
	case Straighten:
		sheet.edit(Touched::Curves, [&, from = from, to = to](Phrase &p)
		{
			for (auto &point : p.curve(target))
				if (point.time >= from && point.time <= to)
					point.bend = 0.0f;
		});
		break;
	case Cut:
		sheet.copy(lane, sheet.piece());
		sheet.erase(lane, sheet.piece());
		break;
	case Copy: sheet.copy(lane, sheet.piece()); break;
	case Paste: sheet.paste(target, at); break;
	case Duplicate: sheet.duplicate(lane, sheet.piece()); break;
	case SelectAll: sheet.select(0.0, sheet.drawn().length); break;
	}
}

void PhraseCurve::showMenu(juce::Point<float> position)
{
	const bool some = !curve().empty(), free = !sheet.isLocked(target);
	auto menu = shapesMenu ? shapesMenu() : juce::PopupMenu();
	if (shapesMenu)
		menu.addSeparator();
	menu.addItem(Remove, "Delete this point", free && pointAt(position).has_value());
	menu.addItem(Straighten, "Straighten the bends", free && some && !isSwitch());
	menu.addItem(Cut, "Cut", free && some);
	menu.addItem(Copy, "Copy", some);
	menu.addItem(Paste, "Paste here", free && sheet.canPaste());
	menu.addItem(Duplicate, "Duplicate", free && some);
	menu.addItem(SelectAll, "Select all");
	menu.showMenuAsync(ui::menuOptions(*this).withTargetScreenArea(juce::Rectangle<int>(1, 1).withPosition(localPointToGlobal(position.toInt()))),
		[safe = juce::Component::SafePointer<PhraseCurve>(this), position](int result)
		{
			if (safe != nullptr && result > 0)
				safe->run(result, position);
		});
}

bool PhraseCurve::keyPressed(const juce::KeyPress &key)
{
	if (PhraseBoard::keyPressed(key))
		return true;
	const int code = key.getKeyCode();
	if (const auto wanted = clipActOf(key))
		act(*wanted);
	else if (code == juce::KeyPress::escapeKey && (selected || sheet.view().hasSelection()))
	{
		selected.reset();
		sheet.select(0.0, 0.0);
	}
	else
		return false;
	return true;
}

void PhraseCurve::act(instrument::ClipAct wanted)
{
	using instrument::ClipAct;
	switch (wanted)
	{
	case ClipAct::SelectAll: return run(SelectAll, pasting());
	case ClipAct::Cut: return run(Cut, pasting());
	case ClipAct::Copy: return run(Copy, pasting());
	case ClipAct::Paste: return run(Paste, pasting());
	case ClipAct::Duplicate: return run(Duplicate, pasting());
	case ClipAct::Delete:
		if (selected)
			run(Remove, {frame.x(selected->time), frame.y(selected->value)});
		else if (sheet.view().hasSelection())
			sheet.confirmErase(PhraseEdit::lane(target));
		break;
	}
}

void PhraseCurve::mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &wheel)
{
	if (!withNotes && !e.mods.isCommandDown() && !e.mods.isShiftDown() && wheel.deltaY != 0.0f)
		if (auto *list = findParentComponentOfClass<juce::Viewport>(); list && list->canScrollVertically())
			return juce::Component::mouseWheelMove(e, wheel);
	PhraseBoard::mouseWheelMove(e, wheel);
}

void PhraseCurve::mouseMove(const juce::MouseEvent &e)
{
	PhraseBoard::mouseMove(e);
	const auto gesture = dragAt(e);
	setMouseCursor(gesture == Drag::Draw ? juce::MouseCursor::CrosshairCursor : gesture == Drag::Point ? juce::MouseCursor::DraggingHandCursor
		: gesture == Drag::Bend ? juce::MouseCursor::UpDownResizeCursor : gesture == Drag::Stretch ? juce::MouseCursor::IBeamCursor : juce::MouseCursor::NormalCursor);
	setTooltip("Drag to draw. Drag a point to move it. Shift-drag selects a group. Ctrl-drag draws over points. Alt bends a segment.");
}
