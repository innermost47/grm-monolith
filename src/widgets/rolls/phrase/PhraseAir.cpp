// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/rolls/phrase/PhraseAir.h"
#include "core/rolls/BreathFinder.h"
#include "core/rolls/BreathMarks.h"
#include "core/rolls/PhraseEdit.h"
#include "core/winds/AirForecast.h"
#include "models/window/ui.hpp"
#include "style/IconLibrary.h"
#include "widgets/rolls/phrase/PhrasePainter.h"
#include "widgets/sequencer/ClipKeys.h"
#include "style/MenuPlace.h"

using instrument::BreathMark;
using instrument::BreathMarks;
using instrument::Phrase;
using instrument::PhraseEdit;
using Touched = PhraseSheet::Touched;

namespace
{
	constexpr float COMMA = 15.0f, EDGE = 5.0f; // px
	constexpr float SAME = 0.02f;				// of the lungs: the second time round is the first one again
	enum MenuItem { Remove = 1, Cut, Copy, Paste, Duplicate, SelectAll };
}

PhraseAir::PhraseAir(PhraseSheet &shared) : PhraseBoard(shared) { setName("Phrase air"); }

void PhraseAir::setFlat(bool on)
{
	flat = on;
	setInterceptsMouseClicks(!on, !on);
}

void PhraseAir::foresee(const instrument::BodyModuleParams &sound, bool changed, bool blows)
{
	const auto now = sheet.data().phrases.get(sheet.getPattern());
	const double seconds = sheet.getVoice().secondsPerQuarter;
	if (!changed && now == counted && seconds == tempo && blows == somebody)
		return;
	counted = now;
	tempo = seconds;
	somebody = blows;
	blown = sound;
	known = blows && instrument::AirForecast::knows(sound);
	air = known && now != nullptr ? instrument::AirForecast(*now, blown, sheet.grid().barQuarters(), tempo).read() : instrument::AirLine{};
	repaint();
}

int PhraseAir::findBreaths()
{
	if (!known || counted == nullptr || displaysLock())
		return 0;
	int written = 0;
	auto p = sheet.phrase();
	written = instrument::BreathFinder::place(p, blown, sheet.grid().barQuarters(), tempo);
	if (written > 0)
		sheet.edit(Touched::Notes, [&](Phrase &now) { now.breaths = p.breaths; });
	return written;
}

double PhraseAir::usual() const { return tempo > 0.0 ? BreathMarks::USUAL / tempo : 0.5; }

juce::String PhraseAir::silence() const
{
	return !somebody ? "Nobody blows here: these breaths wait" : air.endless ? "The air never runs out here. A comma cuts the note all the same" : "A click writes a breath";
}

void PhraseAir::paintLine(juce::Graphics &g, bool secondTime) const
{
	const auto &line = secondTime ? air.again : air.first;
	if (line.empty())
		return;
	const double origin = secondTime ? air.turned : 0.0, perPixel = frame.quarters(1.0f);
	juce::Path path;
	bool begun = false, differs = !secondTime;
	const double from = std::max(frame.start, origin), to = std::min(frame.end, origin + air.step * static_cast<double>(line.size()));
	for (double t = from; t < to; t += perPixel)
	{
		const float share = air.at(t, secondTime);
		differs = differs || std::abs(share - air.at(t, false)) > SAME;
		const juce::Point<float> at{frame.x(t), frame.y(share)};
		begun ? path.lineTo(at) : path.startNewSubPath(at);
		begun = true;
	}
	if (!begun || !differs)
		return;
	const auto ink = sheet.ink();
	if (secondTime)
	{
		constexpr float DASHES[] = {3.0f, 4.0f};
		juce::Path dashed;
		juce::PathStrokeType(1.0f).createDashedStroke(dashed, path, DASHES, 2);
		g.setColour(ink.withAlpha(0.7f));
		g.fillPath(dashed);
		return;
	}
	g.setColour(ink.brighter(0.2f));
	g.strokePath(path, juce::PathStrokeType(flat ? 1.0f : 1.6f));
	if (flat)
		return;
	path.lineTo(frame.x(to), frame.area.getBottom());
	path.lineTo(frame.x(from), frame.area.getBottom());
	path.closeSubPath();
	g.setColour(ink.withAlpha(0.16f));
	g.fillPath(path);
}

void PhraseAir::paintComma(juce::Graphics &g, const BreathMark &mark, juce::Colour colour, bool written) const
{
	const auto span = plotArea().withLeft(frame.x(mark.start)).withRight(std::max(frame.x(mark.start) + 2.0f, frame.x(std::min(mark.end(), sheet.drawn().length))));
	g.setColour(colour.withMultipliedAlpha(written ? 0.18f : 0.26f));
	g.fillRect(span);
	const float size = std::min(COMMA, plotArea().getHeight());
	IconLibrary::getInstance().draw(g, ui::IconId::breathRunsOut, juce::Rectangle<float>(size, size).withCentre({span.getCentreX(), plotArea().getY() + 0.5f * size + (flat ? 0.0f : 3.0f)}), colour);
}

void PhraseAir::paintBoard(juce::Graphics &g)
{
	const auto &palette = ui::palette();
	paintLine(g, false);
	paintLine(g, true);
	if (air.first.empty() && !flat && (sheet.drawn().breaths.empty() || !somebody))
	{
		g.setColour(juce::Colour(palette.mediumGrey));
		g.setFont(juce::FontOptions(ui::Typography{}.regular));
		g.drawFittedText(silence(), plotArea().reduced(8.0f, 0.0f).toNearestInt(), juce::Justification::centred, 1);
	}
	const juce::Colour red(palette.ember);
	for (const auto &one : air.gaspsAgain)
		paintComma(g, one, red.withAlpha(0.65f), false);
	for (const auto &one : air.gasps)
		paintComma(g, one, red, false);
	for (const auto &one : sheet.drawn().breaths)
		if (one.end() > frame.start && one.start < frame.end)
			paintComma(g, one, juce::Colour(selected == one || inSelection(one.start) ? palette.gold : palette.warmWhite).withAlpha(somebody ? 1.0f : 0.5f), true);
}

juce::String PhraseAir::describe(juce::Point<float> position) const
{
	const double t = frame.time(position.x);
	if (BreathMarks::at(sheet.drawn().breaths, t) != nullptr)
		return "A breath in";
	if (gaspAt(position) != nullptr)
		return "Out of air: the player stops to breathe in. A click writes this breath";
	const float share = air.at(t, false);
	return share < 0.0f ? silence() : "Air " + juce::String(juce::roundToInt(100.0f * share)) + " %";
}

std::optional<PhraseAir::Hold> PhraseAir::holdAt(juce::Point<float> position) const
{
	for (const auto &one : sheet.drawn().breaths)
	{
		const float left = frame.x(one.start), right = frame.x(one.end()), edge = std::min(EDGE, 0.3f * (right - left));
		if (position.x < left - EDGE || position.x > right + EDGE)
			continue;
		return Hold{one, position.x < left + edge ? Drag::Start : position.x > right - edge ? Drag::End : Drag::Move};
	}
	return {};
}

const BreathMark *PhraseAir::gaspAt(juce::Point<float> position) const
{
	for (const auto *all : {&air.gasps, &air.gaspsAgain})
		for (const auto &one : *all)
			if (position.x >= std::min(frame.x(one.start), frame.x(one.start + 0.5 * one.length) - 0.5f * COMMA) && position.x <= std::max(frame.x(one.end()), frame.x(one.start + 0.5 * one.length) + 0.5f * COMMA))
				return &one;
	return nullptr;
}

void PhraseAir::write(BreathMark mark)
{
	auto p = before;
	p.breaths.erase(std::remove(p.breaths.begin(), p.breaths.end(), grabbed), p.breaths.end());
	p.breaths.push_back(mark);
	BreathMarks::arrange(p.breaths);
	if (const auto *one = BreathMarks::at(p.breaths, mark.start))
		selected = *one;
	sheet.publish(std::move(p), Touched::Notes);
}

void PhraseAir::mouseDown(const juce::MouseEvent &e)
{
	grabKeyboardFocus();
	sheet.hand = instrument::AIR_LANE;
	if (e.mods.isPopupMenu())
		return showMenu(e.position);
	grab = e.position;
	grabTime = frame.time(e.position.x);
	selected.reset();
	drag = Drag::None;
	if (e.mods.isMiddleButtonDown())
	{
		drag = Drag::Pan;
		return beginPan(e);
	}
	sheet.select(0.0, 0.0);
	if (e.mods.isShiftDown())
	{
		drag = Drag::Stretch;
		return;
	}
	if (displaysLock())
		return repaint();
	before = sheet.phrase();
	sheet.begin();
	editing = true;
	if (const auto hold = holdAt(e.position))
	{
		drag = hold->by;
		grabbed = hold->mark;
		selected = grabbed;
		return repaint();
	}
	grabbed = {};
	drag = Drag::End;
	const auto *gasp = gaspAt(e.position);
	BreathMark fresh{gasp != nullptr ? gasp->start : sheet.snapped(grabTime, e.mods), usual()};
	fresh.start = std::clamp(fresh.start, 0.0, std::max(0.0, before.length - BreathMarks::LEAST));
	write(fresh);
	if (selected)
	{
		before = sheet.phrase();
		grabbed = *selected;
		grabTime = frame.time(e.position.x);
	}
}

void PhraseAir::mouseDrag(const juce::MouseEvent &e)
{
	if (drag == Drag::Pan)
		return pan(e);
	if (drag == Drag::Stretch)
		return sheet.select(sheet.snapped(grabTime, e.mods), sheet.snapped(frame.time(e.position.x), e.mods));
	if (drag == Drag::None || !editing || e.getDistanceFromDragStart() < CLICK_SLOP)
		return;
	const double by = frame.time(e.position.x) - grabTime;
	auto now = grabbed;
	if (drag == Drag::Move)
		now.start = std::clamp(sheet.snapped(grabbed.start + by, e.mods), 0.0, std::max(0.0, before.length - grabbed.length));
	else if (drag == Drag::Start)
	{
		now.start = std::clamp(grabbed.start + by, 0.0, grabbed.end() - BreathMarks::LEAST);
		now.length = grabbed.end() - now.start;
	}
	else
		now.length = std::clamp(grabbed.length + by, BreathMarks::LEAST, std::max(BreathMarks::LEAST, before.length - grabbed.start));
	write(now);
	tell(e.position);
}

void PhraseAir::mouseUp(const juce::MouseEvent &)
{
	drag = Drag::None;
	if (std::exchange(editing, false))
		sheet.end();
}

void PhraseAir::remove(BreathMark mark)
{
	sheet.confirm(true, "Delete a breath", "Delete this breath? The note goes on through it.", [this, mark]
	{
		sheet.edit(Touched::Notes, [&](Phrase &p) { p.breaths.erase(std::remove(p.breaths.begin(), p.breaths.end(), mark), p.breaths.end()); });
		selected.reset();
	});
}

void PhraseAir::showMenu(juce::Point<float> position)
{
	const bool some = !sheet.drawn().breaths.empty(), free = !displaysLock();
	const auto hold = holdAt(position);
	juce::PopupMenu menu;
	menu.addItem(Remove, "Delete this breath", free && hold.has_value());
	menu.addItem(Cut, "Cut", free && some);
	menu.addItem(Copy, "Copy", some);
	menu.addItem(Paste, "Paste here", free && sheet.canPaste());
	menu.addItem(Duplicate, "Duplicate", free && some);
	menu.addItem(SelectAll, "Select all");
	menu.showMenuAsync(ui::menuOptions(*this).withTargetScreenArea(juce::Rectangle<int>(1, 1).withPosition(localPointToGlobal(position.toInt()))),
		[safe = juce::Component::SafePointer<PhraseAir>(this), hold, position](int result)
		{
			using instrument::ClipAct;
			if (safe == nullptr || result <= 0)
				return;
			if (result == Remove)
				return safe->remove(hold->mark);
			if (result == Paste)
				return safe->sheet.paste(instrument::AIR_LANE, std::min(safe->sheet.snapped(safe->frame.time(position.x), {}), safe->sheet.drawn().length));
			safe->act(result == Cut ? ClipAct::Cut : result == Copy ? ClipAct::Copy : result == Duplicate ? ClipAct::Duplicate : ClipAct::SelectAll);
		});
}

void PhraseAir::act(instrument::ClipAct wanted)
{
	using instrument::ClipAct;
	const auto lane = PhraseEdit::lane(instrument::AIR_LANE);
	if (displaysLock() && wanted != ClipAct::SelectAll && wanted != ClipAct::Copy)
		return;
	switch (wanted)
	{
	case ClipAct::SelectAll: return sheet.select(0.0, sheet.drawn().length);
	case ClipAct::Cut:
		sheet.copy(lane, sheet.piece());
		return sheet.erase(lane, sheet.piece());
	case ClipAct::Copy: return sheet.copy(lane, sheet.piece());
	case ClipAct::Paste: return sheet.paste(instrument::AIR_LANE, std::min(sheet.snapped(frame.time(pasting().x), {}), sheet.drawn().length));
	case ClipAct::Duplicate: return sheet.duplicate(lane, sheet.piece());
	case ClipAct::Delete:
		if (selected)
			remove(*selected);
		else if (sheet.view().hasSelection())
			sheet.confirmErase(lane);
	}
}

bool PhraseAir::keyPressed(const juce::KeyPress &key)
{
	if (PhraseBoard::keyPressed(key))
		return true;
	if (const auto wanted = clipActOf(key))
		act(*wanted);
	else if (key.getKeyCode() == juce::KeyPress::escapeKey && (selected || sheet.view().hasSelection()))
	{
		selected.reset();
		sheet.select(0.0, 0.0);
	}
	else
		return false;
	return true;
}

void PhraseAir::mouseMove(const juce::MouseEvent &e)
{
	PhraseBoard::mouseMove(e);
	const auto hold = displaysLock() ? std::optional<Hold>{} : holdAt(e.position);
	setMouseCursor(!hold ? juce::MouseCursor::PointingHandCursor : hold->by == Drag::Move ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::LeftRightResizeCursor);
	setTooltip("A click writes a breath, where the note is cut. Drag it to move it, its edges to make it longer. Shift-drag selects a group.");
}
