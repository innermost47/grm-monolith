// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/gestures/GestureMoveList.h"
#include <algorithm>
#include "widgets/modules/ModuleViews.h"

GestureMoveList::GestureMoveList(UiContext &context, int m, int s) : ui(context), module(m), slot(s), moves(context.state, m, s)
{
	setName("Moves");
	frame(0.0);
	ui.frames.add(this);
}

GestureMoveList::~GestureMoveList() { ui.frames.remove(this); }

std::vector<instrument::GestureRoute> GestureMoveList::held() const
{
	std::vector<instrument::GestureRoute> all;
	for (int route = 0; route < instrument::gestures::ROUTES; ++route)
		all.push_back(moves.at(route));
	return all;
}

void GestureMoveList::frame(double)
{
	auto now = held();
	const bool same = std::equal(now.begin(), now.end(), known.begin(), known.end(), [](const auto &a, const auto &b) { return a.module == b.module && a.target == b.target; });
	if (same && names == ui.modules.version())
		return;
	known = std::move(now);
	names = ui.modules.version();
	shown.clear();
	for (const int route : moves.taken())
	{
		shown.push_back(std::make_unique<GestureMoveRow>(ui, module, slot, route));
		addAndMakeVisible(*shown.back());
	}
	resized();
	if (onChange)
		onChange();
}

void GestureMoveList::resized()
{
	const int pitch = juce::jmin(GestureMoveRow::HEIGHT + GAP, getHeight() / juce::jmax(1, rows()));
	for (std::size_t i = 0; i < shown.size(); ++i)
		shown[i]->setBounds(0, static_cast<int>(i) * pitch, getWidth(), pitch - GAP);
}
