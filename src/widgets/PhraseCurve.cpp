// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PhraseCurve.h"
#include <cmath>
#include "../core/GestureTargets.h"
#include "../core/PhraseEdit.h"
#include "../models/ui.hpp"
#include "../style/MenuPlace.h"
#include "ClipKeys.h"
#include "PhrasePainter.h"

using instrument::Phrase;
using instrument::PhraseEdit;
using Touched = PhraseSheet::Touched;

namespace
{
	constexpr float POINT_RADIUS = 2.6f, BEND_PIXELS = 60.0f; // for a full bend
	enum MenuItem { Remove = 1, Straighten, Cut, Copy, Paste, Duplicate, SelectAll, MENU_ITEMS };
}

PhraseCurve::PhraseCurve(PhraseSheet &shared) : PhraseBoard(shared) { show(target); }

void PhraseCurve::show(int which)
{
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
	PhraseBoard::follow();
}

void PhraseCurve::paintUnder(juce::Graphics &g)
{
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
		g.drawText(sheet.isLocked(target) ? "Locked" : "Its movement is drawn here", plotArea(), juce::Justification::centred);
		return;
	}
	PhrasePainter::curve(g, frame, p, target, sheet.ink().brighter(0.2f), 1.8f, true);
	for (const auto &point : p.curve(target))
		if (point.time >= frame.start && point.time <= frame.end)
		{
			g.setColour(juce::Colour(inSelection(point.time) ? palette.gold : palette.warmWhite).withAlpha(0.85f));
			g.fillEllipse(juce::Rectangle<float>(2.0f * POINT_RADIUS, 2.0f * POINT_RADIUS).withCentre({frame.x(point.time), frame.y(point.value)}));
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
	if (e.mods.isAltDown())
		return pointAt(e.position) ? Drag::Point : segmentAt(e.position) ? Drag::Bend : Drag::None;
	return Drag::Draw;
}

void PhraseCurve::mouseDown(const juce::MouseEvent &e)
{
	grabKeyboardFocus();
	sheet.setLane(target);
	sheet.hand = target;
	if (e.mods.isPopupMenu())
		return showMenu(e.position);
	grab = e.position;
	grabTime = frame.time(e.position.x);
	before = sheet.phrase();
	drag = dragAt(e);
	switch (drag)
	{
	case Drag::Pan: return beginPan(e);
	case Drag::Stretch: return sheet.select(0.0, 0.0);
	case Drag::Point: grabbed = *pointAt(e.position); break;
	case Drag::Bend: grabbed = *segmentAt(e.position); break;
	case Drag::Draw: break;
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
	// Going back over the stroke draws it again.
	while (!stroke.empty() && (t >= grabTime ? stroke.back().time >= t : stroke.back().time <= t))
		stroke.pop_back();
	stroke.push_back({t, travel});
	auto points = stroke;
	if (points.front().time > points.back().time)
		std::reverse(points.begin(), points.end());
	auto p = before;
	PhraseEdit::write(p, target, points.front().time, points.back().time, isSwitch() ? points : PhraseEdit::simplify(points, instrument::PHRASE_STROKE_TOLERANCE));
	sheet.publish(std::move(p), Touched::Curves);
}

void PhraseCurve::mouseDrag(const juce::MouseEvent &e)
{
	auto p = before;
	auto &points = p.curve(target);
	const float up = grab.y - e.position.y;
	switch (drag)
	{
	case Drag::Pan: return pan(e);
	case Drag::Stretch: return sheet.select(sheet.snapped(grabTime, e.mods), sheet.snapped(frame.time(e.position.x), e.mods));
	case Drag::Draw: drawTo(e.position); break;
	case Drag::Point:
	{
		auto &point = points[grabbed];
		const double low = grabbed > 0 ? points[grabbed - 1].time : 0.0, high = grabbed + 1 < points.size() ? points[grabbed + 1].time : p.length;
		point.time = juce::jlimit(low, high, sheet.snapped(point.time + frame.time(e.position.x) - grabTime, e.mods));
		point.value = juce::jlimit(0.0f, 1.0f, point.value + up / frame.area.getHeight());
		if (isSwitch())
			point.value = std::round(point.value);
		sheet.publish(std::move(p), Touched::Curves);
		break;
	}
	case Drag::Bend:
	{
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
	default:
		if (item >= MENU_ITEMS && onMenu)
			onMenu(item);
		break;
	}
}

void PhraseCurve::showMenu(juce::Point<float> position)
{
	const bool some = !curve().empty(), free = !sheet.isLocked(target);
	juce::PopupMenu menu;
	if (extendMenu)
		extendMenu(menu, position);
	menu.addSeparator();
	menu.addItem(Remove, "Delete this point", free && pointAt(position).has_value());
	menu.addItem(Straighten, "Straighten the bends", free && some && !isSwitch());
	menu.addItem(Cut, "Cut", free && some);
	menu.addItem(Copy, "Copy", some);
	menu.addItem(Paste, "Paste here", free && sheet.clipboard.length > 0.0);
	menu.addItem(Duplicate, "Duplicate", free && some);
	menu.addItem(SelectAll, "Select all");
	menu.showMenuAsync(ui::menuOptions(*this).withTargetScreenArea(juce::Rectangle<int>(1, 1).withPosition(localPointToGlobal(position.toInt()))),
		[safe = juce::Component::SafePointer<PhraseCurve>(this), position](int result)
		{
			if (safe != nullptr && result != 0)
				safe->run(result, position);
		});
}

bool PhraseCurve::keyPressed(const juce::KeyPress &key)
{
	const int code = key.getKeyCode();
	if (const auto wanted = clipActOf(key))
		act(*wanted);
	else if (code == juce::KeyPress::escapeKey && sheet.view().hasSelection())
		sheet.select(0.0, 0.0);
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
		if (sheet.view().hasSelection())
			sheet.confirmErase(PhraseEdit::lane(target));
		break;
	}
}

void PhraseCurve::mouseMove(const juce::MouseEvent &e)
{
	PhraseBoard::mouseMove(e);
	const auto gesture = dragAt(e);
	setMouseCursor(gesture == Drag::Draw ? juce::MouseCursor::CrosshairCursor : gesture == Drag::Point ? juce::MouseCursor::DraggingHandCursor
		: gesture == Drag::Bend ? juce::MouseCursor::UpDownResizeCursor : gesture == Drag::Stretch ? juce::MouseCursor::IBeamCursor : juce::MouseCursor::NormalCursor);
	setTooltip("A drag draws. Shift-drag: select a stretch. Alt-drag: a point, or bend the line. Right-click: shapes and more.");
}
