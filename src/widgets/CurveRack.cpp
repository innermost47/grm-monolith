// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "CurveRack.h"
#include "../core/GestureShapes.h"
#include "../core/PhraseEdit.h"
#include "../models/ui.hpp"
#include "../style/MenuPlace.h"

using instrument::GestureShapes;
using instrument::Phrase;
using instrument::PhraseEdit;
using Touched = PhraseSheet::Touched;

namespace
{
	constexpr int GAP = 2, BUTTON = 22, INSET = 4;
	constexpr int NOTES_LEAST = 116; // px the notes keep
	constexpr float NOTES_SHARE = 0.42f;
	constexpr int SHAPE_ID = 1000;
	enum Shape { Reset, Flat, FirstReady };
}

CurveRack::CurveRack(UiContext &context, PhraseSheet &shared, const TrackKnobs &controls)
	: ui(context), sheet(shared), knobs(controls), plus(ui::IconId::plus, "Add the curve of a knob"),
	  away(ui::IconId::caretDown, "Put every curve away, or bring them back. They play all the same.", IconButton::Behaviour::toggle, ui::IconId::caretUp)
{
	setName("Curves");
	plus.setName("Add a curve");
	plus.onClick = [this] { chooseTarget(); };
	away.setName("Put the curves away");
	away.onClick = [this] { hide(away.getToggleState()); };
	addAndMakeVisible(plus);
	addAndMakeVisible(away);
	setTooltip("Click a folded curve to open it");
}

CurveRack::Lane CurveRack::makeLane()
{
	Lane lane{std::make_unique<PhraseCurve>(sheet), std::make_unique<PhraseCurveHead>()};
	auto &board = *lane.board;
	auto &head = *lane.head;
	board.onReadout = [this](const juce::String &text) { if (onReadout) onReadout(text); };
	board.value = [this](int target, float travel) { return knobs.describe(target, travel); };
	board.extendMenu = [this, &board](juce::PopupMenu &menu, juce::Point<float>) { fillShapes(menu, board.getTarget()); };
	board.onMenu = [this, &board](int result) { applyShape(board.getTarget(), result - SHAPE_ID); };
	head.onShapes = [this, &board, &head] { chooseShape(board.getTarget(), head); };
	head.onRemove = [this, &board] { remove(board.getTarget()); };
	head.onLock = [this, &board](bool on) { sheet.lock(board.getTarget(), on); };
	head.onFold = [this, &board] { fold(board.getTarget(), !isFolded(board.getTarget())); };
	addChildComponent(board);
	addChildComponent(head);
	return lane;
}

bool CurveRack::isFolded(int target) const { return (folds().load() >> target & 1) != 0; }

void CurveRack::fold(int target, bool on)
{
	folds().store(on ? folds().load() | 1 << target : folds().load() & ~(1 << target));
	if (onHeight)
		onHeight();
	place();
}

void CurveRack::hide(bool on)
{
	ui.view.curvesHidden.store(on);
	if (onHeight)
		onHeight();
	place();
}

void CurveRack::open()
{
	shown.clear();
	asked = {};
	first = 0;
}

void CurveRack::bring(int target)
{
	if (std::find(shown.begin(), shown.end(), target) == shown.end())
	{
		shown.insert(shown.begin(), target);
		first = 0;
	}
	sheet.setLane(target);
}

void CurveRack::add(int target)
{
	asked[static_cast<std::size_t>(target)] = true;
	ui.view.curvesHidden.store(false);
	fold(target, false);
	bring(target);
}

// The curves that are drawn, those that were added, and the one in the hand: those already in view keep their place.
void CurveRack::list()
{
	const auto &phrase = sheet.drawn();
	const int front = sheet.view().lane;
	const auto belongs = [&](int t) { return t == front || asked[static_cast<std::size_t>(t)] || !phrase.curve(t).empty(); };
	shown.erase(std::remove_if(shown.begin(), shown.end(), [&](int t) { return !belongs(t); }), shown.end());
	for (int t = instrument::NOTE_LANE + 1; t < instrument::LfoRateBase; ++t)
		if (belongs(t) && std::find(shown.begin(), shown.end(), t) == shown.end())
			shown.push_back(t);
}

void CurveRack::follow()
{
	list();
	if (onHeight)
		onHeight();
	place();
}

void CurveRack::advance()
{
	for (auto &lane : lanes)
		if (lane.board->isVisible())
			lane.board->movePlayhead();
	bool renamed = false;
	for (int t = instrument::NOTE_LANE + 1; t < instrument::LfoRateBase; ++t)
	{
		auto &was = known[static_cast<std::size_t>(t)];
		const auto now = knobs.control(t);
		renamed |= now.label != was.label || now.heard != was.heard;
		was = now;
	}
	if (renamed)
		place();
}

int CurveRack::heightIn(int boards) const
{
	if (isHidden() || shown.empty())
		return FOOT;
	const auto folded = static_cast<int>(std::count_if(shown.begin(), shown.end(), [this](int t) { return isFolded(t); }));
	const int open = static_cast<int>(shown.size()) - folded, lines = folded * FOLDED;
	const int room = juce::jmax(0, boards - FOOT - juce::jmax(NOTES_LEAST, juce::roundToInt(NOTES_SHARE * static_cast<float>(boards))));
	const int each = open > 0 ? juce::jlimit(LEAST, MOST, (boards - NOTES_LEAST - lines) / (open + 2)) : 0;
	return FOOT + juce::jmin(room, lines + open * each);
}

void CurveRack::place()
{
	auto area = getLocalBounds().withTrimmedBottom(FOOT);
	while (lanes.size() < shown.size())
		lanes.push_back(makeLane());
	// What does not fit open is a line; what does not fit as a line is reached with the wheel.
	const int count = isHidden() ? 0 : static_cast<int>(shown.size());
	int open = 0;
	for (int i = 0; i < count; ++i)
		open += !isFolded(shown[static_cast<std::size_t>(i)]);
	while (open > 0 && open * LEAST + (count - open) * FOLDED > area.getHeight())
		--open;
	const int each = open > 0 ? juce::jlimit(LEAST, MOST, (area.getHeight() - (count - open) * FOLDED) / open) : 0;
	seen = static_cast<std::size_t>(open > 0 ? count : juce::jmin(count, area.getHeight() / FOLDED));
	first = juce::jmin(first, static_cast<std::size_t>(count) - seen);
	int left = open;
	for (std::size_t i = 0; i < lanes.size(); ++i)
	{
		auto &lane = lanes[i];
		const bool there = i >= first && i < first + seen;
		lane.board->setVisible(there);
		lane.head->setVisible(there);
		if (!there)
			continue;
		const int target = shown[i];
		const bool flat = isFolded(target) || left <= 0;
		if (!flat)
			--left;
		auto row = area.removeFromTop(flat ? FOLDED : each).withTrimmedBottom(GAP);
		if (lane.board->getTarget() != target)
			lane.board->show(target);
		lane.board->setFlat(flat);
		lane.head->show(knobs.control(target), ui::moduleInk(sheet.getTrack()), target == sheet.view().lane, flat, sheet.isLocked(target));
		lane.head->setBounds(row.removeFromLeft(HEAD));
		lane.board->setBounds(row);
		lane.board->follow();
	}
	away.setToggleState(isHidden(), juce::dontSendNotification);
	away.setVisible(!shown.empty());
	repaint(foot());
}

void CurveRack::resized()
{
	auto line = foot().reduced(INSET, (FOOT - BUTTON) / 2);
	plus.setBounds(line.removeFromLeft(BUTTON));
	away.setBounds(line.removeFromRight(BUTTON));
	place();
}

void CurveRack::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	g.setColour(juce::Colour(p.obsidian));
	g.fillRoundedRectangle(getLocalBounds().toFloat(), 8.0f);
	const auto count = static_cast<int>(shown.size()), missing = count - static_cast<int>(seen);
	const auto curves = [](int n) { return juce::String(n) + (n == 1 ? " curve" : " curves"); };
	const auto text = isHidden() && count > 0 ? curves(count) + " put away" : missing > 0 ? curves(missing) + " more with the wheel" : juce::String("Add a curve");
	g.setColour(juce::Colour(p.mediumGrey));
	g.setFont(juce::FontOptions(ui::Typography{}.regular));
	g.drawText(text, foot().withTrimmedLeft(INSET + BUTTON + 8).withTrimmedRight(BUTTON + 8), juce::Justification::centredLeft);
}

void CurveRack::mouseUp(const juce::MouseEvent &e)
{
	if (!e.mouseWasClicked())
		return;
	if (foot().contains(e.getPosition()))
		return chooseTarget();
	for (const auto &lane : lanes)
		if (lane.board->isVisible() && lane.board->getBounds().contains(e.getPosition()))
			return fold(lane.board->getTarget(), false);
}

void CurveRack::mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &wheel)
{
	const int way = turns.steps(wheel), most = isHidden() ? 0 : static_cast<int>(shown.size() - juce::jmin(shown.size(), seen));
	if (way == 0 || e.mods.isCommandDown())
		return;
	first = static_cast<std::size_t>(juce::jlimit(0, most, static_cast<int>(first) - way));
	place();
}

juce::PopupMenu CurveRack::choices() const
{
	juce::PopupMenu menu;
	knobs.fill(menu, sheet.drawn());
	return menu;
}

void CurveRack::chooseTarget()
{
	choices().showMenuAsync(ui::menuOptions(plus), [safe = juce::Component::SafePointer<CurveRack>(this)](int result)
	{
		if (safe != nullptr && result > instrument::NOTE_LANE)
			safe->add(result);
	});
}

void CurveRack::remove(int target)
{
	if (sheet.drawn().curve(target).empty())
		return forget(target);
	sheet.confirm(false, "Delete a curve", "Delete the curve of " + juce::String(knobs.control(target).label) + "? The knob is given back.", [this, target]
	{
		sheet.edit(Touched::Curves, [target](Phrase &p) { p.curve(target).clear(); });
		forget(target);
	});
}

void CurveRack::forget(int target)
{
	asked[static_cast<std::size_t>(target)] = false;
	sheet.setLane(sheet.view().lane == target ? static_cast<int>(instrument::NOTE_LANE) : sheet.view().lane);
}

void CurveRack::fillShapes(juce::PopupMenu &menu, int target) const
{
	const bool free = !sheet.isLocked(target);
	menu.addSectionHeader(knobs.control(target).label);
	menu.addItem(SHAPE_ID + Reset, "Reset: give the knob back", free && !sheet.drawn().curve(target).empty());
	menu.addItem(SHAPE_ID + Flat, "Flat, where the knob stands", free);
	menu.addSeparator();
	int id = SHAPE_ID + FirstReady;
	const auto &own = GestureShapes::of(target);
	for (const auto &shape : own)
		menu.addItem(id++, shape.name, free);
	if (!own.empty())
		menu.addSeparator();
	for (const auto &shape : GestureShapes::common())
		menu.addItem(id++, shape.name, free);
}

void CurveRack::chooseShape(int target, juce::Component &from)
{
	sheet.setLane(target);
	juce::PopupMenu menu;
	fillShapes(menu, target);
	menu.showMenuAsync(ui::menuOptions(from), [safe = juce::Component::SafePointer<CurveRack>(this), target](int result)
	{
		if (safe != nullptr && result >= SHAPE_ID)
			safe->applyShape(target, result - SHAPE_ID);
	});
}

void CurveRack::applyShape(int target, int index)
{
	if (index == Reset)
		return sheet.confirmErase(PhraseEdit::lane(target));
	const auto [from, to] = sheet.stretch();
	const double bar = sheet.grid().barQuarters();
	if (index == Flat)
	{
		const float level = knobs.travel(target);
		return sheet.edit(Touched::Curves, [&, from = from, to = to](Phrase &p) { PhraseEdit::write(p, target, from, to, {{from, level}, {to, level}}); });
	}
	const auto &own = GestureShapes::of(target), &common = GestureShapes::common();
	const auto i = static_cast<std::size_t>(index - FirstReady);
	const auto &shape = i < own.size() ? own[i] : common[i - own.size()];
	sheet.edit(Touched::Curves, [&, from = from, to = to](Phrase &p) { GestureShapes::write(p, target, shape, from, to, bar, 0.0f, 1.0f); });
}
