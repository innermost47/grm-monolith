// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/sequencer/SlotRow.h"
#include "models/window/ui.hpp"

namespace
{
	constexpr float WIDE = 28.0f, GAP = 4.0f, TIGHT_GAP = 2.0f; // px: from that width of a key, the larger space between two of them
	constexpr float CORNER = 10.0f, FONT = 14.0f, MARK = 4.0f, BORDER = 1.5f, WAITING_BORDER = 2.0f;
}

SlotRow::SlotRow(UiContext &context, int count) : ui(context), cells({}, count, GAP), looks(static_cast<std::size_t>(count)) { ui.frames.add(this); }

SlotRow::~SlotRow() { ui.frames.remove(this); }

void SlotRow::setModule(int inkOf)
{
	module = inkOf;
	refresh();
	repaint();
}

void SlotRow::resized()
{
	const auto area = getLocalBounds().toFloat();
	cells = {area, cells.size(), area.getWidth() >= WIDE * static_cast<float>(cells.size()) ? GAP : TIGHT_GAP};
}

void SlotRow::refresh()
{
	bool waits = false;
	for (int i = 0; i < cells.size(); ++i)
	{
		const auto now = look ? look(i) : SlotLook{};
		waits |= now.waiting;
		if (std::exchange(looks[static_cast<std::size_t>(i)], now) != now)
			repaint(slotBounds(i).expanded(1.0f).getSmallestIntegerContainer());
	}
	if (const bool now = !waits || ui.beat.lit(); std::exchange(lit, now) != now)
		repaint();
}

void SlotRow::frame(double)
{
	if (isShowing())
		refresh();
}

void SlotRow::paintSlot(juce::Graphics &g, int slot) const
{
	const auto &p = ui::palette();
	const auto &state = looks[static_cast<std::size_t>(slot)];
	const auto cell = slotBounds(slot);
	const float corner = juce::jmin(CORNER, 0.3f * juce::jmin(cell.getWidth(), cell.getHeight()));
	const auto ink = module < 0 ? juce::Colour(p.gold) : ui::moduleColour(module);
	const auto light = module < 0 ? juce::Colour(p.goldLight) : ink.brighter(0.35f);
	const bool filled = state.heard || (state.waiting ? lit : state.shown);
	g.setColour(state.heard ? light : filled ? ink : juce::Colour(slot == hovered ? p.charcoalLight : p.charcoal));
	g.fillRoundedRectangle(cell, corner);
	g.setColour(juce::Colour(p.darkGrey));
	g.drawRoundedRectangle(cell.reduced(0.5f), corner, 1.0f);
	if (state.waiting ? lit : state.heard)
	{
		const float border = state.waiting ? WAITING_BORDER : BORDER;
		g.setColour(ink);
		g.drawRoundedRectangle(cell.reduced(0.5f * border), corner, border);
	}
	g.setColour(juce::Colour(filled ? p.obsidian : state.used ? p.warmWhite : p.mediumGrey));
	g.setFont(juce::FontOptions(juce::jmin(FONT, 0.8f * cell.getWidth(), 0.7f * cell.getHeight()), juce::Font::bold));
	g.drawText(juce::String(slot + 1), cell, juce::Justification::centred, false);
	if (state.used && !filled)
	{
		g.setColour(ink);
		g.fillEllipse(juce::Rectangle<float>(MARK, MARK).withCentre({cell.getCentreX(), cell.getBottom() - MARK}));
	}
}

void SlotRow::paint(juce::Graphics &g)
{
	for (int i = 0; i < cells.size(); ++i)
		if (g.clipRegionIntersects(slotBounds(i).getSmallestIntegerContainer()))
			paintSlot(g, i);
}

void SlotRow::hover(int slot)
{
	if (std::exchange(hovered, slot) == slot)
		return;
	setTooltip(slot >= 0 && tip ? tip(slot) : juce::String());
	repaint();
}

void SlotRow::mouseMove(const juce::MouseEvent &e) { hover(cells.at(e.position)); }
void SlotRow::mouseExit(const juce::MouseEvent &) { hover(-1); }

void SlotRow::mouseDown(const juce::MouseEvent &e)
{
	const int slot = cells.at(e.position);
	if (slot < 0)
		return;
	if (const auto &act = e.mods.isPopupMenu() ? onMenu : onPick)
		act(slot);
	refresh();
}
