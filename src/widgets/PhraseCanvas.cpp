// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PhraseCanvas.h"
#include <cmath>
#include "../core/GestureTargets.h"
#include "../core/PhraseEdit.h"
#include "../core/Tuning.h"
#include "PhrasePainter.h"

using instrument::NOTE_LANE;
using instrument::Phrase;
using instrument::PhraseEdit;

namespace
{
	constexpr float LOOP_HEIGHT = 9.0f, RULER_HEIGHT = 13.0f, PLOT_MARGIN = 5.0f;
	constexpr float REACH = 6.0f;	  // pixels around a point, an edge or a curve
	constexpr float POINT_RADIUS = 3.0f;
	constexpr float CLICK_SLOP = 3.0f; // pixels a click may move
	constexpr double ZOOM_PER_NOTCH = 1.6, SCROLL_PER_NOTCH = 0.5;
	constexpr double MIN_VISIBLE = 0.25; // quarter notes
	constexpr double BEND_PIXELS = 60.0; // for a full bend
	constexpr double VELOCITY_PIXELS = 80.0;
}

PhraseCanvas::PhraseCanvas(instrument::SequencerData &sequencer, instrument::EditHistory &history)
	: data(sequencer), edits(history), vblankAttachment(this, [this](double) { refresh(); })
{
	setName("Phrase canvas");
	setWantsKeyboardFocus(true);
}

void PhraseCanvas::show(int newPattern, int newTrack, instrument::PhraseView newView, juce::Colour newColour)
{
	pattern = newPattern;
	track = newTrack;
	shown = newView;
	colour = newColour;
	drawn = data.phrases.get(pattern, track);
	resized();
	fitPitch();
	changed();
}

void PhraseCanvas::changed()
{
	repaint();
	if (onChange)
		onChange();
}

void PhraseCanvas::setLane(int lane)
{
	shown.lane = lane;
	changed();
}

void PhraseCanvas::setView(double start, double end)
{
	const double longest = std::max(phrase().length * 1.05, MIN_VISIBLE);
	const double span = juce::jlimit(MIN_VISIBLE, longest, end - start);
	shown.start = juce::jlimit(0.0, longest - span, start);
	shown.end = shown.start + span;
	frame.start = shown.start;
	frame.end = shown.end;
	changed();
}

void PhraseCanvas::fit() { setView(0.0, phrase().length); }

void PhraseCanvas::fitPitch() { frame.fitNotes(phrase().notes); }

std::pair<double, double> PhraseCanvas::stretch() const
{
	if (shown.hasSelection())
		return {shown.selectionStart, shown.selectionEnd};
	return {0.0, phrase().length};
}

void PhraseCanvas::resized()
{
	auto area = getLocalBounds().toFloat();
	loopStrip = area.removeFromTop(LOOP_HEIGHT);
	ruler = area.removeFromTop(RULER_HEIGHT);
	frame.area = area.reduced(0.0f, PLOT_MARGIN);
	frame.start = shown.start;
	frame.end = shown.end;
}

void PhraseCanvas::refresh()
{
	if (!isShowing())
		return;
	const auto now = data.phrases.get(pattern, track);
	if (now != drawn)
	{
		drawn = now;
		if (drag == Drag::none)
			fitPitch();
		changed();
	}
	const double playhead = data.phrasePattern.load() == pattern ? data.phrasePositions[static_cast<size_t>(track)].load() : -1.0;
	if (playhead == drawnPlayhead)
		return;
	if (followPlayhead && playhead >= 0.0 && drag == Drag::none && (playhead < shown.start || playhead > shown.end))
		setView(playhead, playhead + shown.end - shown.start);
	for (const double at : {drawnPlayhead, playhead})
		if (at >= 0.0)
			repaint(juce::Rectangle<float>(frame.x(at) - 2.0f, 0.0f, 5.0f, static_cast<float>(getHeight())).getSmallestIntegerContainer());
	drawnPlayhead = playhead;
}

void PhraseCanvas::paint(juce::Graphics &g)
{
	const auto p = drawn != nullptr ? *drawn : Phrase{};
	const auto grid = data.grid(data.timing(pattern));
	const auto full = getLocalBounds().toFloat();
	const auto plot = full.withTop(ruler.getBottom());
	g.setColour(juce::Colour(palette.charcoalDark));
	g.fillRect(full);

	if (onNotes())
	{
		for (int n = frame.lowNote; n <= frame.highNote; ++n)
			if (const int c = n % 12; c == 1 || c == 3 || c == 6 || c == 8 || c == 10)
			{
				g.setColour(juce::Colour(palette.obsidian).withAlpha(0.45f));
				g.fillRect(frame.area.withTop(frame.area.getBottom() - static_cast<float>(n - frame.lowNote + 1) * frame.rowHeight()).withHeight(frame.rowHeight()));
			}
	}
	PhrasePainter::grid(g, frame, grid, snap);
	g.setColour(juce::Colour(palette.obsidian).withAlpha(0.6f));
	if (const float end = frame.x(p.length); end < full.getRight())
		g.fillRect(plot.withLeft(end));

	if (shown.hasSelection())
	{
		g.setColour(juce::Colour(palette.warmWhite).withAlpha(0.10f));
		g.fillRect(plot.withLeft(frame.x(shown.selectionStart)).withRight(frame.x(shown.selectionEnd)));
	}

	const juce::Colour front(palette.warmWhite);
	if (onNotes())
	{
		if (ghosts)
			for (int t = NOTE_LANE + 1; t < instrument::LfoRateBase; ++t)
				PhrasePainter::curve(g, frame, p, t, front.withAlpha(0.2f), 1.0f, false);
		PhrasePainter::notes(g, frame, p, colour, true);
	}
	else
	{
		if (ghosts)
		{
			PhrasePainter::notes(g, frame, p, colour.withAlpha(0.16f), false);
			for (int t = NOTE_LANE + 1; t < instrument::LfoRateBase; ++t)
				if (t != shown.lane)
					PhrasePainter::curve(g, frame, p, t, front.withAlpha(0.16f), 1.0f, false);
		}
		PhrasePainter::curve(g, frame, p, shown.lane, colour.brighter(0.2f), 1.8f, true);
		for (const auto &point : p.curve(shown.lane))
			if (point.time >= shown.start && point.time <= shown.end)
			{
				const bool selected = inSelection(point.time);
				g.setColour(selected ? juce::Colour(palette.gold) : front);
				g.fillEllipse(juce::Rectangle<float>(2.0f * POINT_RADIUS, 2.0f * POINT_RADIUS).withCentre({frame.x(point.time), frame.y(point.value)}));
			}
		if (p.curve(shown.lane).empty())
		{
			g.setColour(juce::Colour(palette.mediumGrey));
			g.setFont(juce::FontOptions(11.0f));
			g.drawText("The knob is free. Double-click to add a point, or pick a shape.", plot, juce::Justification::centred);
		}
	}
	if (onNotes() && p.notes.empty())
	{
		g.setColour(juce::Colour(palette.mediumGrey));
		g.setFont(juce::FontOptions(11.0f));
		g.drawText("Double-click and drag to hold a note.", plot, juce::Justification::centred);
	}

	g.setColour(juce::Colour(palette.obsidian));
	g.fillRect(loopStrip);
	g.setColour(juce::Colour(palette.gold).withAlpha(p.loop ? 0.75f : 0.2f));
	g.fillRoundedRectangle(loopStrip.withLeft(frame.x(p.loopStart)).withRight(frame.x(p.loopEnd)).reduced(0.0f, 1.0f), 2.0f);
	g.setColour(juce::Colour(palette.goldLight).withAlpha(p.loop ? 1.0f : 0.4f));
	g.fillRect(frame.x(p.loopStart), loopStrip.getY(), 3.0f, loopStrip.getHeight());
	g.fillRect(frame.x(p.loopEnd) - 3.0f, loopStrip.getY(), 3.0f, loopStrip.getHeight());

	g.setColour(juce::Colour(palette.charcoal));
	g.fillRect(ruler);
	g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
	const double bar = grid.barQuarters(), perPixel = (frame.end - frame.start) / frame.area.getWidth();
	double step = bar;
	while (step / perPixel < 34.0)
		step *= 2.0;
	const double beat = 4.0 / grid.denominator();
	const bool showBeats = beat / perPixel >= 34.0;
	if (showBeats)
		step = beat;
	for (double k = std::floor(frame.start / step); k * step <= std::min(frame.end, p.length); k += 1.0)
	{
		const double t = k * step;
		const bool onBar = std::abs(std::remainder(t, bar)) < 1e-6;
		g.setColour(juce::Colour(onBar ? palette.warmWhite : palette.mediumGrey));
		const float x = frame.x(t);
		g.fillRect(x, ruler.getY() + (onBar ? 2.0f : 7.0f), 1.0f, ruler.getHeight());
		g.drawText(onBar ? juce::String(static_cast<juce::int64>(std::llround(t / bar)) + 1) : PhrasePainter::position(t, grid),
				   juce::Rectangle<float>(x + 3.0f, ruler.getY(), 50.0f, ruler.getHeight()), juce::Justification::centredLeft, false);
	}

	if (drawnPlayhead >= 0.0)
	{
		g.setColour(juce::Colour(recording ? palette.terracotta : palette.gold));
		g.fillRect(frame.x(drawnPlayhead) - 0.75f, 0.0f, 1.5f, full.getHeight());
	}
}

bool PhraseCanvas::isSwitch() const { return instrument::GestureTargets::isSwitch(shown.lane); }

double PhraseCanvas::snapped(double time, const juce::ModifierKeys &mods) const
{
	if (snap > 0.0 && !mods.isCommandDown())
		time = std::round(time / snap) * snap;
	return std::max(0.0, time);
}

std::optional<std::size_t> PhraseCanvas::pointAt(const Phrase &p, juce::Point<float> position) const
{
	if (onNotes())
		return {};
	std::optional<std::size_t> nearest;
	float best = REACH;
	const auto &points = p.curve(shown.lane);
	for (std::size_t i = 0; i < points.size(); ++i)
		if (const float d = position.getDistanceFrom({frame.x(points[i].time), frame.y(points[i].value)}); d <= best)
		{
			best = d;
			nearest = i;
		}
	return nearest;
}

std::optional<std::size_t> PhraseCanvas::noteAt(const Phrase &p, juce::Point<float> position) const
{
	if (!onNotes())
		return {};
	// The last one is drawn above the others.
	for (std::size_t i = p.notes.size(); i-- > 0;)
		if (frame.bounds(p.notes[i]).expanded(REACH * 0.5f, 0.0f).contains(position))
			return i;
	return {};
}

bool PhraseCanvas::nearCurve(const Phrase &p, juce::Point<float> position) const
{
	const auto &points = p.curve(shown.lane);
	const double t = frame.time(position.x);
	return !onNotes() && !points.empty() && t <= p.length && std::abs(frame.y(Phrase::valueAt(points, t, isSwitch())) - position.y) <= REACH;
}

PhraseCanvas::Drag PhraseCanvas::dragAt(const Phrase &p, const juce::MouseEvent &e) const
{
	const auto at = e.position;
	if (e.mods.isMiddleButtonDown())
		return Drag::pan;
	if (loopStrip.contains(at))
	{
		const float start = frame.x(p.loopStart), end = frame.x(p.loopEnd);
		if (std::abs(at.x - end) <= REACH)
			return Drag::loopEnd;
		if (std::abs(at.x - start) <= REACH)
			return Drag::loopStart;
		return at.x > start && at.x < end ? Drag::loopMove : Drag::none;
	}
	if (ruler.contains(at))
		return Drag::select;
	if (const auto i = noteAt(p, at))
	{
		const auto &n = p.notes[*i];
		const auto box = frame.bounds(n);
		if (e.mods.isAltDown())
			return Drag::velocity;
		const float edge = std::min(REACH, box.getWidth() * 0.25f + REACH * 0.5f);
		if (at.x > box.getRight() - edge)
			return Drag::noteEnd;
		if (at.x < box.getX() + edge)
			return Drag::noteStart;
		return Drag::group;
	}
	if (pencil)
		return Drag::draw;
	if (const auto i = pointAt(p, at))
		return inSelection(p.curve(shown.lane)[*i].time) ? Drag::group : Drag::point;
	if (nearCurve(p, at))
		return e.mods.isAltDown() && !isSwitch() ? Drag::bend : inSelection(frame.time(at.x)) ? Drag::group : Drag::point;
	return Drag::select;
}

void PhraseCanvas::addPoint(Phrase &p, juce::Point<float> position, const juce::ModifierKeys &mods)
{
	const double t = std::min(snapped(frame.time(position.x), mods), p.length);
	const float value = frame.travel(position.y);
	grabbed = static_cast<std::size_t>(PhraseEdit::insert(p.curve(shown.lane), {t, isSwitch() ? std::round(value) : value}));
}

void PhraseCanvas::addNote(Phrase &p, juce::Point<float> position, const juce::ModifierKeys &mods)
{
	double t = frame.time(position.x);
	if (snap > 0.0 && !mods.isCommandDown())
		t = std::floor(t / snap + 1e-9) * snap;
	instrument::PhraseNote n;
	n.start = t;
	n.length = snap > 0.0 ? snap : instrument::SEQ_STEP_IN_QUARTERS;
	n.note = juce::jlimit(0, 127, frame.note(position.y));
	if (t >= p.length)
		return;
	p.notes.push_back(n);
	p.arrange();
	grabbed = static_cast<std::size_t>(std::find(p.notes.begin(), p.notes.end(), n) - p.notes.begin());
}

void PhraseCanvas::beginDrag(const juce::MouseEvent &e)
{
	origin = phrase();
	grab = e.position;
	grabTime = frame.time(e.position.x);
	moved = false;
	drag = dragAt(origin, e);
	const bool twice = e.getNumberOfClicks() == 2;
	const auto note = noteAt(origin, e.position);
	const auto point = pointAt(origin, e.position);
	if (note)
		grabbed = *note;
	if (point)
		grabbed = *point;

	if (drag == Drag::pan || drag == Drag::none || (drag == Drag::select && ruler.contains(e.position)))
		return;
	edits.beginSequence();
	editing = true;
	if (twice && (note || point))
	{
		if (note)
			origin.notes.erase(origin.notes.begin() + static_cast<std::ptrdiff_t>(*note));
		else
			origin.curve(shown.lane).erase(origin.curve(shown.lane).begin() + static_cast<std::ptrdiff_t>(*point));
		publish(origin);
		drag = Drag::none;
		return;
	}
	if (onNotes() && !note && (drag == Drag::draw || twice))
	{
		const auto before = origin.notes.size();
		addNote(origin, e.position, e.mods);
		publish(origin);
		drag = origin.notes.size() > before ? Drag::noteEnd : Drag::none;
		return;
	}
	if (drag == Drag::draw)
	{
		stroke.clear();
		drawTo(e.position);
		return;
	}
	if ((drag == Drag::select && twice && !onNotes()) || (drag == Drag::point && !point))
	{
		// On the curve the new point takes the curve's own height, so that a plain click changes nothing audible.
		auto at = e.position;
		if (drag == Drag::point)
			at.y = frame.y(Phrase::valueAt(origin.curve(shown.lane), std::min(snapped(grabTime, e.mods), origin.length), isSwitch()));
		addPoint(origin, at, e.mods);
		grab.y = at.y;
		publish(origin);
		drag = Drag::point;
	}
}

void PhraseCanvas::mouseDown(const juce::MouseEvent &e)
{
	grabKeyboardFocus();
	if (e.mods.isPopupMenu())
	{
		showMenu(e.position);
		return;
	}
	beginDrag(e);
}

void PhraseCanvas::drawTo(juce::Point<float> position)
{
	const double t = juce::jlimit(0.0, origin.length, frame.time(position.x));
	const float value = isSwitch() ? std::round(frame.travel(position.y)) : frame.travel(position.y);
	// Going back over the stroke draws it again.
	while (!stroke.empty() && ((t >= grabTime) ? stroke.back().time >= t : stroke.back().time <= t))
		stroke.pop_back();
	stroke.push_back({t, value});
	auto points = stroke;
	if (points.front().time > points.back().time)
		std::reverse(points.begin(), points.end());
	auto p = origin;
	PhraseEdit::write(p, shown.lane, points.front().time, points.back().time,
					  isSwitch() ? points : PhraseEdit::simplify(points, instrument::PHRASE_STROKE_TOLERANCE));
	publish(std::move(p));
}

void PhraseCanvas::mouseDrag(const juce::MouseEvent &e)
{
	if (drag == Drag::none)
		return;
	if (!moved && e.position.getDistanceFrom(grab) < CLICK_SLOP && drag != Drag::draw)
		return;
	moved = true;
	const double now = frame.time(e.position.x);
	const double shift = now - grabTime;
	auto p = origin;
	switch (drag)
	{
	case Drag::pan:
	{
		const double by = frame.quarters(e.position.x - grab.x);
		grab = e.position;
		setView(shown.start - by, shown.end - by);
		return;
	}
	case Drag::select:
	{
		const double a = snapped(grabTime, e.mods), b = snapped(now, e.mods);
		shown.selectionStart = std::min(a, b);
		shown.selectionEnd = std::min(std::max(a, b), origin.length);
		changed();
		return;
	}
	case Drag::draw:
		drawTo(e.position);
		return;
	case Drag::point:
	{
		auto &curve = p.curve(shown.lane);
		if (grabbed >= curve.size())
			return;
		const double low = grabbed > 0 ? curve[grabbed - 1].time : 0.0;
		const double high = grabbed + 1 < curve.size() ? curve[grabbed + 1].time : p.length;
		auto &point = curve[grabbed];
		point.time = juce::jlimit(low, high, snapped(point.time + shift, e.mods));
		point.value = juce::jlimit(0.0f, 1.0f, point.value + (grab.y - e.position.y) / frame.area.getHeight());
		if (isSwitch())
			point.value = std::round(point.value);
		break;
	}
	case Drag::bend:
	{
		auto &curve = p.curve(shown.lane);
		const auto next = std::upper_bound(curve.begin(), curve.end(), grabTime, [](double t, const auto &q) { return t < q.time; });
		if (next == curve.begin() || next == curve.end())
			return;
		auto &from = *(next - 1);
		const float up = (grab.y - e.position.y) / static_cast<float>(BEND_PIXELS) * (next->value >= from.value ? 1.0f : -1.0f);
		from.bend = juce::jlimit(-1.0f, 1.0f, from.bend + up);
		break;
	}
	case Drag::group:
	{
		// A grabbed note moves alone unless it is in the selection.
		const bool single = onNotes() && !inSelection(origin.notes[grabbed].start);
		if (single)
		{
			auto &n = p.notes[grabbed];
			n.start = juce::jlimit(0.0, p.length - 0.01, snapped(n.start + shift, e.mods));
			n.note = juce::jlimit(0, 127, n.note + frame.note(e.position.y) - frame.note(grab.y));
			break;
		}
		const double quarters = snap > 0.0 && !e.mods.isCommandDown() ? std::round(shift / snap) * snap : shift;
		PhraseEdit::shift(p, PhraseEdit::lane(shown.lane), shown.selectionStart, shown.selectionEnd, quarters,
						  frame.note(e.position.y) - frame.note(grab.y), isSwitch() ? 0.0f : (grab.y - e.position.y) / frame.area.getHeight());
		break;
	}
	case Drag::noteStart:
	{
		auto &n = p.notes[grabbed];
		const double end = n.end();
		n.start = juce::jlimit(0.0, end - instrument::PHRASE_MIN_NOTE, snapped(n.start + shift, e.mods));
		n.length = end - n.start;
		break;
	}
	case Drag::noteEnd:
	{
		auto &n = p.notes[grabbed];
		n.length = std::max(instrument::PHRASE_MIN_NOTE, std::min(snapped(n.end() + shift, e.mods), p.length) - n.start);
		break;
	}
	case Drag::velocity:
	{
		auto &n = p.notes[grabbed];
		n.velocity = juce::jlimit(0.05f, 1.0f, n.velocity + (grab.y - e.position.y) / static_cast<float>(VELOCITY_PIXELS));
		break;
	}
	case Drag::loopStart:
		p.loopStart = juce::jlimit(0.0, p.loopEnd - instrument::PHRASE_MIN_NOTE, snapped(now, e.mods));
		break;
	case Drag::loopEnd:
		p.loopEnd = juce::jlimit(p.loopStart + instrument::PHRASE_MIN_NOTE, p.length, snapped(now, e.mods));
		break;
	case Drag::loopMove:
	{
		const double width = p.loopEnd - p.loopStart;
		p.loopStart = juce::jlimit(0.0, p.length - width, snapped(p.loopStart + shift, e.mods));
		p.loopEnd = p.loopStart + width;
		break;
	}
	case Drag::none:
		return;
	}
	publish(std::move(p));
	readout(e.position);
}

void PhraseCanvas::mouseUp(const juce::MouseEvent &e)
{
	if (drag == Drag::select && !moved && !e.mods.isPopupMenu())
	{
		shown.selectionStart = shown.selectionEnd = 0.0;
		changed();
	}
	if (drag == Drag::group && moved && shown.hasSelection())
	{
		const double shift = frame.time(e.position.x) - grabTime;
		const double quarters = snap > 0.0 && !e.mods.isCommandDown() ? std::round(shift / snap) * snap : shift;
		if (!onNotes() || inSelection(origin.notes[grabbed].start))
		{
			shown.selectionStart = std::max(0.0, shown.selectionStart + quarters);
			shown.selectionEnd = std::max(0.0, shown.selectionEnd + quarters);
		}
	}
	drag = Drag::none;
	if (editing)
		edits.endSequence();
	editing = false;
	fitPitch();
	changed();
}

void PhraseCanvas::publish(Phrase p)
{
	p.enabled = true;
	p.arrange();
	data.phrases.set(pattern, track, std::move(p));
	drawn = data.phrases.get(pattern, track);
	changed();
}

void PhraseCanvas::edit(const std::function<void(Phrase &)> &change)
{
	edits.beginSequence();
	auto p = phrase();
	change(p);
	publish(std::move(p));
	fitPitch();
	edits.endSequence();
}

void PhraseCanvas::readout(juce::Point<float> position)
{
	if (!onReadout)
		return;
	if (!getLocalBounds().toFloat().contains(position))
	{
		onReadout({});
		return;
	}
	const auto grid = data.grid(data.timing(pattern));
	juce::String text = PhrasePainter::position(std::max(0.0, frame.time(position.x)), grid);
	if (onNotes())
	{
		if (const auto &p = drawn; p != nullptr && noteAt(*p, position))
		{
			const auto &n = p->notes[*noteAt(*p, position)];
			text << "   " << juce::String(instrument::Tuning::noteName(n.note)) << "   velocity " << juce::roundToInt(100.0f * n.velocity) << " %";
		}
		else
			text << "   " << juce::String(instrument::Tuning::noteName(juce::jlimit(0, 127, frame.note(position.y))));
	}
	else if (describe)
		text << "   " << describe(shown.lane, isSwitch() ? std::round(frame.travel(position.y)) : frame.travel(position.y));
	onReadout(text);
}

void PhraseCanvas::mouseMove(const juce::MouseEvent &e)
{
	readout(e.position);
	const auto now = drawn != nullptr ? *drawn : Phrase{};
	using Cursor = juce::MouseCursor;
	juce::String tip;
	switch (dragAt(now, e))
	{
	case Drag::loopStart:
	case Drag::loopEnd:
		setMouseCursor(Cursor::LeftRightResizeCursor);
		tip = "Loop end: drag. The loop button keeps this range when it is off.";
		break;
	case Drag::noteStart:
	case Drag::noteEnd: setMouseCursor(Cursor::LeftRightResizeCursor); break;
	case Drag::loopMove:
	case Drag::group:
		setMouseCursor(Cursor::DraggingHandCursor);
		if (onNotes())
			tip = "Drag to move, the edges to resize, Alt-drag for the velocity, double-click to remove";
		break;
	case Drag::point:
		setMouseCursor(Cursor::PointingHandCursor);
		tip = "Drag to move, Alt-drag the line to bend it, double-click a point to remove it, Ctrl to ignore the grid";
		break;
	case Drag::bend:
	case Drag::velocity: setMouseCursor(Cursor::UpDownResizeCursor); break;
	case Drag::draw: setMouseCursor(Cursor::CrosshairCursor); break;
	default: setMouseCursor(Cursor::NormalCursor); break;
	}
	setTooltip(tip);
}

void PhraseCanvas::mouseExit(const juce::MouseEvent &)
{
	if (onReadout)
		onReadout({});
}

void PhraseCanvas::mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &wheel)
{
	const double span = shown.end - shown.start;
	if (e.mods.isCommandDown())
	{
		// The moment under the pointer stays there.
		const double at = frame.time(e.position.x), share = (at - shown.start) / span;
		const double longest = std::max(phrase().length * 1.05, MIN_VISIBLE);
		const double zoomed = juce::jlimit(MIN_VISIBLE, longest, span * std::pow(ZOOM_PER_NOTCH, -4.0 * wheel.deltaY));
		setView(at - share * zoomed, at + (1.0 - share) * zoomed);
		return;
	}
	const double by = -(std::abs(wheel.deltaX) > std::abs(wheel.deltaY) ? wheel.deltaX : wheel.deltaY) * SCROLL_PER_NOTCH * span;
	setView(shown.start + by, shown.end + by);
}

void PhraseCanvas::copySelection(instrument::PhraseLanes lanes)
{
	const auto [from, to] = stretch();
	clipboard = PhraseEdit::copy(phrase(), lanes, from, to);
}

void PhraseCanvas::duplicate(instrument::PhraseLanes lanes)
{
	const auto [from, to] = stretch();
	const double length = to - from;
	edit([&](Phrase &p)
		 {
		const auto clip = PhraseEdit::copy(p, lanes, from, to);
		if (to + length > p.length)
			PhraseEdit::resize(p, to + length);
		PhraseEdit::paste(p, clip, to); });
	shown.selectionStart = to;
	shown.selectionEnd = to + length;
	setView(shown.start, std::max(shown.end, shown.selectionEnd));
}

void PhraseCanvas::run(int item, juce::Point<float> position)
{
	const auto lane = PhraseEdit::lane(shown.lane);
	const auto [from, to] = stretch();
	const double at = std::min(snapped(frame.time(position.x), {}), phrase().length);
	switch (item)
	{
	case ADD:
		edit([&](Phrase &p) { onNotes() ? addNote(p, position, {}) : addPoint(p, position, {}); });
		break;
	case REMOVE:
		edit([&](Phrase &p)
			 {
			if (const auto n = noteAt(p, position))
				p.notes.erase(p.notes.begin() + static_cast<std::ptrdiff_t>(*n));
			else if (const auto i = pointAt(p, position))
				p.curve(shown.lane).erase(p.curve(shown.lane).begin() + static_cast<std::ptrdiff_t>(*i)); });
		break;
	case STRAIGHTEN:
		edit([&](Phrase &p)
			 {
			for (auto &point : p.curve(shown.lane))
				if (point.time >= from && point.time <= to)
					point.bend = 0.0f; });
		break;
	case SPLIT: edit([&](Phrase &p) { PhraseEdit::split(p, at); }); break;
	case CUT:
		copySelection(lane);
		edit([&](Phrase &p) { PhraseEdit::erase(p, lane, from, to); });
		break;
	case COPY: copySelection(lane); break;
	case COPY_ALL: copySelection(PhraseEdit::everyLane()); break;
	case PASTE:
		// A curve copied alone goes to the curve shown.
		edit([&](Phrase &p) { PhraseEdit::paste(p, PhraseEdit::onLane(clipboard, shown.lane), at); });
		break;
	case DUPLICATE: duplicate(lane); break;
	case DUPLICATE_ALL: duplicate(PhraseEdit::everyLane()); break;
	case DELETE: edit([&](Phrase &p) { PhraseEdit::erase(p, lane, from, to); }); break;
	case SELECT_ALL:
		shown.selectionStart = 0.0;
		shown.selectionEnd = phrase().length;
		changed();
		break;
	case LOOP_SELECTION:
		edit([&](Phrase &p)
			 {
			p.loop = true;
			p.loopStart = from;
			p.loopEnd = to; });
		break;
	case ZOOM_SELECTION: setView(from, to); break;
	case FIT: fit(); break;
	default: break;
	}
}

void PhraseCanvas::showMenu(juce::Point<float> position)
{
	const auto p = phrase();
	const bool onItem = noteAt(p, position) || pointAt(p, position);
	const bool selected = shown.hasSelection();
	juce::PopupMenu menu;
	if (onItem)
		menu.addItem(REMOVE, onNotes() ? "Delete note" : "Delete point");
	else
		menu.addItem(ADD, onNotes() ? "Add a note here" : "Add a point here");
	if (onNotes())
		menu.addItem(SPLIT, "Split the note here", noteAt(p, position).has_value());
	else
		menu.addItem(STRAIGHTEN, selected ? "Straighten the selection" : "Straighten the curve", !p.curve(shown.lane).empty() && !isSwitch());
	menu.addSeparator();
	menu.addItem(CUT, "Cut", selected);
	menu.addItem(COPY, "Copy", selected);
	menu.addItem(COPY_ALL, "Copy with every curve", selected);
	menu.addItem(PASTE, "Paste here", clipboard.length > 0.0);
	menu.addItem(DUPLICATE, "Duplicate", selected);
	menu.addItem(DUPLICATE_ALL, selected ? "Duplicate with every curve" : "Duplicate the whole phrase");
	menu.addItem(DELETE, selected ? "Delete the selection" : "Clear this lane");
	menu.addSeparator();
	menu.addItem(LOOP_SELECTION, "Loop the selection", selected);
	menu.addItem(ZOOM_SELECTION, "Zoom to the selection", selected);
	menu.addItem(SELECT_ALL, "Select all");
	menu.addItem(FIT, "Show the whole phrase");
	if (extendMenu)
		extendMenu(menu);
	menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(
						   juce::Rectangle<int>(1, 1).withPosition(localPointToGlobal(position.toInt()))),
					   [safe = juce::Component::SafePointer<PhraseCanvas>(this), position](int result)
					   {
						   if (safe != nullptr)
							   safe->run(result, position);
					   });
}

bool PhraseCanvas::keyPressed(const juce::KeyPress &key)
{
	const auto command = juce::ModifierKeys::commandModifier;
	const juce::Point<float> middle(frame.x(shown.hasSelection() ? shown.selectionStart : std::max(shown.start, 0.0)), frame.area.getCentreY());
	const auto is = [&](char c) { return key == juce::KeyPress(c, command, 0); };
	if (key == juce::KeyPress::escapeKey && shown.hasSelection())
	{
		shown.selectionStart = shown.selectionEnd = 0.0;
		changed();
		return true;
	}
	if (is('A'))
		run(SELECT_ALL, middle);
	else if (is('V') && clipboard.length > 0.0)
	{
		run(PASTE, middle);
	}
	else if (!shown.hasSelection())
		return false;
	else if (key == juce::KeyPress::deleteKey || key == juce::KeyPress::backspaceKey)
		run(DELETE, middle);
	else if (is('C'))
		run(COPY, middle);
	else if (is('X'))
		run(CUT, middle);
	else if (is('D'))
		run(DUPLICATE, middle);
	else
		return false;
	return true;
}
