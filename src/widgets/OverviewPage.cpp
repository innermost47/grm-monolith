// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "OverviewPage.h"

namespace
{
	constexpr int GAP = 10, SIDE = 236;
}

OverviewPage::OverviewPage(UiContext &context) : ui(context), open(context.view.cards, instrument::NUM_MODULES), sympathy(context), room(context)
{
	setName("Overview");
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
	{
		cards.push_back(std::make_unique<ModuleCard>(ui, m));
		cards.back()->getPower().onTurn = [this, m](bool on) { turned(m, on); };
		cards.back()->onFold = [this, m]
		{
			open.fold(m, powered());
			lay();
		};
		folds.push_back(std::make_unique<ModuleFold>(ui, m));
		folds.back()->getPower().onTurn = [this, m](bool on) { turned(m, on); };
		folds.back()->onOpen = [this, m] { unfold(m); };
		addChildComponent(*cards.back());
		addChildComponent(*folds.back());
	}
	addAndMakeVisible(sympathy);
	addAndMakeVisible(room);
	ui.frames.add(this);
}

OverviewPage::~OverviewPage() { ui.frames.remove(this); }

unsigned OverviewPage::powered() const
{
	unsigned on = 0;
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
		on |= ui.modules.of(m).bodyOff() ? 0u : 1u << m;
	return on;
}

void OverviewPage::turned(int module, bool on)
{
	on ? open.unfold(module, powered()) : open.fold(module, powered());
	lay();
}

void OverviewPage::unfold(int module)
{
	ui.view.module.store(module); // every view shows the module that is worked on
	open.unfold(module, powered());
	lay();
}

void OverviewPage::frame(double)
{
	// A preset, a pattern or a host turns the switches too.
	if (isShowing() && std::exchange(heard, ui.modules.version()) != ui.modules.version() && open.open(powered()) != shown)
		lay();
}

void OverviewPage::resized() { lay(); }

void OverviewPage::lay()
{
	auto area = getLocalBounds();
	auto side = area.removeFromRight(SIDE);
	shown = open.open(powered());
	int cardsOpen = 0;
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
		cardsOpen += static_cast<int>(shown >> m & 1u);
	const int folded = instrument::NUM_MODULES - cardsOpen;
	int spread = area.getWidth() - instrument::NUM_MODULES * GAP - folded * ModuleFold::WIDTH, left = cardsOpen;
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
	{
		auto &card = *cards[static_cast<std::size_t>(m)];
		auto &fold = *folds[static_cast<std::size_t>(m)];
		const bool whole = (shown >> m & 1u) != 0;
		const int width = whole ? spread / left : ModuleFold::WIDTH;
		if (whole)
		{
			spread -= width;
			--left;
		}
		auto &one = whole ? static_cast<juce::Component &>(card) : fold;
		one.setBounds(area.removeFromLeft(width));
		area.removeFromLeft(GAP);
		card.setVisible(whole);
		fold.setVisible(!whole);
		card.setFoldable(cardsOpen > 1);
	}
	sympathy.setBounds(side.removeFromTop((side.getHeight() - GAP) / 2));
	side.removeFromTop(GAP);
	room.setBounds(side);
}
