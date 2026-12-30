// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/recording/TakeCanvas.h"
#include <array>
#include <cmath>
#include "models/recording/TakeAct.hpp"
#include "widgets/recording/TakeClock.h"

namespace
{
	constexpr float LANE_GAP = 6.0f, NEAR = 8.0f, HANDLE = 22.0f, DOT = 4.5f, MAGNET = 7.0f, STILL = 3.0f, EDGE = 7.0f; // px
	constexpr float LABEL = 70.0f, LABEL_NEAR = 6.0f;												   // px between two times of the ruler
	constexpr double LONGEST_FADE = 20.0;															   // s
	constexpr int REPEAT_MS = 30;																	   // a stretch that is pulled beyond the edge goes on

	void dot(juce::Graphics &g, float x, float y) { g.fillEllipse(x - DOT, y - DOT, 2.0f * DOT, 2.0f * DOT); }
}

using instrument::TakeAct;

TakeCanvas::TakeCanvas(instrument::TakeSession &session) : take(session)
{
	setName("Take");
	setTitle("Sound of the take");
	setMouseCursor(juce::MouseCursor::IBeamCursor);
}

TakeInk::Frames TakeCanvas::frames() const { return {take.sight().from, juce::jmax<std::int64_t>(1, take.sight().span()), static_cast<float>(juce::jmax(1, getWidth()))}; }

juce::Rectangle<float> TakeCanvas::lane(int channel) const
{
	const float height = 0.5f * (static_cast<float>(getHeight() - RULER) - LANE_GAP);
	return {0.0f, static_cast<float>(RULER) + static_cast<float>(channel) * (height + LANE_GAP), static_cast<float>(getWidth()), height};
}

std::int64_t TakeCanvas::at(float x) const
{
	const auto to = frames();
	return take.magnet(to.at(x), static_cast<std::int64_t>(MAGNET / to.width * static_cast<float>(to.span)));
}

float TakeCanvas::fadeX(bool in) const
{
	const auto fades = take.edit().heardFades();
	const float x = frames().x(take.edit().shownOf(in ? fades.in : take.edit().heard() - fades.out, false)), wide = static_cast<float>(getWidth());
	return std::abs(x) <= EDGE ? EDGE : std::abs(x - wide) <= EDGE ? wide - EDGE : x; // whole under the hand at both ends
}

std::int64_t TakeCanvas::fadeLimit() const { return juce::jmin(take.edit().heard(), static_cast<std::int64_t>(LONGEST_FADE * take.rate())); }

void TakeCanvas::follow()
{
	if (const auto *peaks = take.peaks(); peaks != nullptr && std::exchange(read, peaks->ready()) != peaks->ready())
		repaint();
	const int now = juce::roundToInt(frames().x(take.playhead()));
	if (now == drawn)
		return;
	for (const int x : {std::exchange(drawn, now), now})
		repaint(x - 2, 0, 5, getHeight());
}

TakeCanvas::Hand TakeCanvas::under(juce::Point<float> where) const
{
	if (!take.isThere())
		return Hand::None;
	const float down = where.y - static_cast<float>(RULER);
	if (!take.is(TakeAct::Original) && down >= -4.0f && down < HANDLE && take.edit().heard() > 0)
		for (const bool in : {true, false})
			if (std::abs(where.x - fadeX(in)) < NEAR)
				return in ? Hand::FadeIn : Hand::FadeOut;
	if (const auto &chosen = take.sight().chosen)
	{
		const auto to = frames();
		if (std::abs(where.x - to.x(chosen->first)) < NEAR)
			return Hand::Left;
		if (std::abs(where.x - to.x(chosen->second)) < NEAR)
			return Hand::Right;
	}
	return Hand::Stretch;
}

void TakeCanvas::mouseMove(const juce::MouseEvent &e)
{
	const auto what = under(e.position);
	setMouseCursor(what == Hand::None ? juce::MouseCursor::NormalCursor : what == Hand::Stretch ? juce::MouseCursor::IBeamCursor : juce::MouseCursor::LeftRightResizeCursor);
	setTooltip(what == Hand::FadeIn ? "Fade in" : what == Hand::FadeOut ? "Fade out" : juce::String());
}

void TakeCanvas::mouseDown(const juce::MouseEvent &e)
{
	hand = e.mods.isPopupMenu() ? Hand::None : under(e.position);
	moved = false;
	before = take.sight().chosen;
	if (hand == Hand::None)
		return;
	if (hand == Hand::FadeIn || hand == Hand::FadeOut)
		return take.grabFades();
	const auto now = at(e.position.x);
	if (hand == Hand::Left)
		anchor = before->second;
	else if (hand == Hand::Right)
		anchor = before->first;
	else if (e.mods.isShiftDown())
	{
		anchor = before ? (now < before->first ? before->second : before->first) : take.sight().playhead;
		moved = true;
		take.choose({juce::jmin(anchor, now), juce::jmax(anchor, now)});
	}
	else
		anchor = now;
	beginDragAutoRepeat(REPEAT_MS);
}

void TakeCanvas::mouseDrag(const juce::MouseEvent &e)
{
	if (hand == Hand::None)
		return;
	const auto &edit = take.edit();
	if (hand == Hand::FadeIn || hand == Hand::FadeOut)
	{
		const auto place = edit.heardOf(frames().at(e.position.x), false);
		auto fades = edit.fades();
		(hand == Hand::FadeIn ? fades.in : fades.out) = juce::jlimit<std::int64_t>(0, fadeLimit(), hand == Hand::FadeIn ? place : edit.heard() - place);
		return take.fade(fades);
	}
	if (!moved && std::abs(e.position.x - e.mouseDownPosition.x) < STILL)
		return;
	moved = true;
	// Beyond the edge, the take comes along.
	const float beyond = e.position.x < 0.0f ? e.position.x : juce::jmax(0.0f, e.position.x - static_cast<float>(getWidth()));
	if (beyond != 0.0f)
	{
		const auto to = frames();
		take.look(take.sight().from + static_cast<std::int64_t>(0.25f * beyond / to.width * static_cast<float>(to.span)), take.sight().span());
	}
	const auto now = at(juce::jlimit(0.0f, static_cast<float>(getWidth()), e.position.x));
	take.choose({juce::jmin(anchor, now), juce::jmax(anchor, now)});
}

void TakeCanvas::mouseUp(const juce::MouseEvent &)
{
	const auto was = std::exchange(hand, Hand::None);
	if (was == Hand::FadeIn || was == Hand::FadeOut)
		take.releaseFades();
	else if (was != Hand::None && moved)
		take.chosen();
	else if (was == Hand::Stretch) // a click: the playhead goes there
	{
		take.choose({});
		take.stand(anchor);
	}
}

void TakeCanvas::cancel()
{
	const auto was = std::exchange(hand, Hand::None);
	if (was == Hand::FadeIn || was == Hand::FadeOut)
		take.dropFades();
	else if (was != Hand::None)
		take.choose(before ? instrument::TakeSession::Stretch{before->first, before->second} : instrument::TakeSession::Stretch{});
}

void TakeCanvas::mouseDoubleClick(const juce::MouseEvent &e)
{
	if (!e.mods.isPopupMenu() && e.position.y > static_cast<float>(RULER))
		take.touch(frames().at(e.position.x));
	hand = Hand::None;
}

void TakeCanvas::mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &wheel)
{
	if (!take.isThere())
		return;
	if (e.mods.isCommandDown() || e.mods.isCtrlDown())
		take.zoom(std::exp2(-2.0 * wheel.deltaY), frames().at(e.position.x));
	else
		take.look(take.sight().from - static_cast<std::int64_t>((wheel.deltaX + wheel.deltaY) * static_cast<double>(take.sight().span())), take.sight().span());
}

void TakeCanvas::mouseMagnify(const juce::MouseEvent &e, float scale) { take.zoom(1.0 / juce::jmax(0.1f, scale), frames().at(e.position.x)); }

juce::String TakeCanvas::told(std::int64_t length) const
{
	if (take.is(TakeAct::Bars))
	{
		const double bars = static_cast<double>(length) / take.tempo().barFrames(take.rate());
		if (const double whole = std::round(bars); whole >= 1.0 && std::abs(bars - whole) < 0.01)
			return juce::String(static_cast<int>(whole)) + (whole > 1.0 ? " bars" : " bar");
		return juce::String(bars, 2) + " bars";
	}
	return take.seconds(length) < 60.0 ? juce::String(take.seconds(length), 2) + " s" : ui::takeClock(take.seconds(length), true);
}

void TakeCanvas::drawRuler(juce::Graphics &g, const TakeInk::Frames &to) const
{
	const auto &p = ui::palette();
	const bool bars = take.is(TakeAct::Bars);
	const double unit = bars ? take.tempo().barFrames(take.rate()) : take.rate(), origin = bars ? static_cast<double>(take.tempo().origin) : 0.0;
	const double wide = to.width / static_cast<double>(to.span) * unit; // px of a bar, or of a second
	const auto steps = bars ? std::vector<double>{1, 2, 4, 8, 16, 32, 64, 128, 256, 512} : std::vector<double>{0.05, 0.1, 0.2, 0.5, 1, 2, 5, 10, 15, 30, 60, 120, 300, 600, 1200};
	double every = steps.back();
	for (const double step : steps)
		if (step * wide > LABEL)
		{
			every = step;
			break;
		}
	const auto line = [&](double x, float strength)
	{
		g.setColour(juce::Colour(p.mediumGrey).withAlpha(strength));
		g.fillRect(static_cast<float>(x), static_cast<float>(RULER), 1.0f, static_cast<float>(getHeight() - RULER));
	};
	const double first = (static_cast<double>(to.from) - origin) / unit, last = (static_cast<double>(to.from + to.span) - origin) / unit;
	if (bars && wide / take.tempo().barQuarters > LABEL * 0.5)
		for (double beat = std::ceil(first * take.tempo().barQuarters); beat < last * take.tempo().barQuarters; ++beat)
			line((beat / take.tempo().barQuarters - first) * wide, 0.14f);
	g.setFont(juce::FontOptions(ui::Typography{}.info));
	for (double i = std::ceil(first / every - 1.0e-9); i * every < last; ++i)
	{
		const double value = i * every, x = (value - first) * wide;
		if (value < 0.0)
			continue; // before the music
		line(x, 0.32f);
		g.setColour(juce::Colour(p.mediumGrey).brighter(0.3f));
		const auto text = bars ? "bar " + juce::String(static_cast<int>(std::llround(value)) + 1) : every < 0.1 ? juce::String(value, 2) : ui::takeClock(value, every < 1.0);
		g.drawText(text, juce::Rectangle<float>(static_cast<float>(x) + LABEL_NEAR, 0.0f, LABEL, static_cast<float>(RULER)), juce::Justification::centredLeft, false);
	}
}

void TakeCanvas::drawMarks(juce::Graphics &g, const TakeInk::Frames &to) const
{
	const auto &p = ui::palette();
	const float middle = lane(0).getBottom() + 0.5f * LANE_GAP;
	g.setFont(juce::FontOptions(ui::Typography{}.info));
	std::int64_t start = 0;
	for (const auto &clip : take.edit().clips())
	{
		const float a = to.x(start), b = to.x(start + clip.length());
		start += clip.length();
		if (b < 0.0f || a > to.width || (!clip.cut && !clip.silent && !clip.pasted))
			continue;
		const auto colour = clip.cut ? juce::Colour(p.terracottaLight) : clip.pasted ? juce::Colour(p.sageGreen) : juce::Colour(p.mediumGrey).brighter(0.3f);
		g.setColour(colour);
		const float dashes[] = {4.0f, 4.0f};
		for (const float x : {a, b})
			if (clip.pasted && !clip.cut)
				g.fillRect(x - 0.75f, static_cast<float>(RULER), 1.5f, static_cast<float>(getHeight() - RULER));
			else
				g.drawDashedLine({x, static_cast<float>(RULER), x, static_cast<float>(getHeight())}, dashes, 2, 1.5f);
		if (const auto word = juce::Rectangle<float>::leftTopRightBottom(juce::jmax(0.0f, a), middle - 9.0f, juce::jmin(to.width, b), middle + 9.0f); word.getWidth() > 44.0f)
			g.drawText(clip.cut ? "cut out" : clip.silent ? "silent" : "pasted", word, juce::Justification::centred, false);
	}
}

void TakeCanvas::drawFades(juce::Graphics &g, const TakeInk::Frames &to) const
{
	const auto &p = ui::palette();
	const auto &edit = take.edit();
	const auto heard = edit.heard();
	if (heard <= 0)
		return;
	const auto fades = edit.heardFades();
	const float top = static_cast<float>(RULER) + 7.0f, low = static_cast<float>(getHeight()) - 3.0f;
	for (const bool in : {true, false})
	{
		const auto length = in ? fades.in : fades.out;
		const float full = to.x(edit.shownOf(in ? fades.in : heard - fades.out, false)), none = to.x(in ? edit.shownOf(0, false) : edit.shownOf(heard, false));
		const float left = juce::jmax(0.0f, juce::jmin(full, none)), right = juce::jmin(to.width, juce::jmax(full, none));
		if (length > 0 && right > left)
		{
			juce::Path curve;
			bool begun = false; // a path that has only its start is still empty
			for (float x = left; x <= right + 1.0f; x += 2.0f)
			{
				const auto place = edit.heardOf(to.at(juce::jmin(x, right)), false);
				const float gain = static_cast<float>(instrument::TakeFades::curve(static_cast<double>(in ? place : heard - place) / static_cast<double>(length)));
				const juce::Point<float> point{juce::jmin(x, right), top + (1.0f - gain) * (low - top)};
				if (!std::exchange(begun, true))
					curve.startNewSubPath(point);
				else
					curve.lineTo(point);
			}
			auto shade = curve;
			shade.lineTo(right, static_cast<float>(RULER));
			shade.lineTo(left, static_cast<float>(RULER));
			shade.closeSubPath();
			g.setColour(juce::Colour(p.obsidian).withAlpha(0.6f));
			g.fillPath(shade);
			g.setColour(juce::Colour(p.warmWhite));
			g.strokePath(curve, juce::PathStrokeType(1.5f));
		}
		g.setColour(juce::Colour(p.warmWhite));
		dot(g, fadeX(in), top);
	}
}

void TakeCanvas::drawChosen(juce::Graphics &g, const TakeInk::Frames &to) const
{
	const auto &chosen = take.sight().chosen;
	if (!chosen)
		return;
	const float a = to.x(chosen->first), b = to.x(chosen->second), top = static_cast<float>(RULER), height = static_cast<float>(getHeight());
	g.setColour(juce::Colour(ui::palette().warmWhite).withAlpha(0.11f));
	g.fillRect(juce::Rectangle<float>::leftTopRightBottom(juce::jmax(0.0f, a), top, juce::jmin(to.width, b), height));
	g.setColour(juce::Colour(ui::palette().warmWhite));
	for (const float x : {a, b})
	{
		g.fillRect(x - 0.75f, top, 1.5f, height - top);
		dot(g, x, height - 9.0f);
	}
	if (const auto word = juce::Rectangle<float>::leftTopRightBottom(juce::jmax(0.0f, a) + 8.0f, height - 18.0f, juce::jmin(to.width, b) - 8.0f, height); word.getWidth() > 86.0f)
	{
		g.setFont(juce::FontOptions(ui::Typography{}.info));
		g.drawText(told(chosen->second - chosen->first) + " selected", word, juce::Justification::centred, false);
	}
}

void TakeCanvas::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	const auto area = getLocalBounds().toFloat();
	juce::Path edge;
	edge.addRoundedRectangle(area, 10.0f);
	g.reduceClipRegion(edge);
	g.fillAll(juce::Colour(p.obsidian));
	if (!take.isThere())
	{
		g.setColour(juce::Colour(p.terracottaLight));
		g.setFont(juce::FontOptions(ui::Typography{}.regular));
		g.drawFittedText("This take is not there any more: its file was moved, renamed or deleted.\n" + take.file().getFullPathName(), getLocalBounds().reduced(20), juce::Justification::centred, 4);
		return;
	}
	const auto to = frames();
	const bool original = take.is(TakeAct::Original);
	drawRuler(g, to);
	for (const int c : {0, 1})
		TakeInk::draw(g, take, to, c, lane(c), 1.0f);
	if (!original)
		drawMarks(g, to);
	g.setColour(juce::Colour(p.mediumGrey).brighter(0.3f));
	g.setFont(juce::FontOptions(ui::Typography{}.info));
	for (const int c : {0, 1})
		g.drawText(c == 0 ? "L" : "R", lane(c).withTrimmedLeft(8.0f).withSize(12.0f, 18.0f).translated(0.0f, c == 0 ? 10.0f : 0.0f), juce::Justification::centredLeft, false);
	if (!original)
		drawFades(g, to);
	drawChosen(g, to);
	g.setColour(juce::Colour(p.warmWhite));
	g.fillRect(juce::jmin(to.x(take.playhead()), to.width - 1.0f) - 1.0f, 0.0f, 2.0f, area.getHeight());
}
