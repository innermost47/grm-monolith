// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/rolls/RollOffer.h"
#include "PluginProcessor.h"
#include "core/modules/ParameterRegistry.h"
#include "widgets/rolls/RollChoice.h"

using instrument::RollKind;

namespace { constexpr int GAP = 5; } // px

RollOffer::RollOffer(UiContext &context, int t) : ui(context), track(t)
{
	setName(juce::String(instrument::ParameterRegistry::modulePrefix(track)) + "rolls");
	setInterceptsMouseClicks(false, true);
	for (int k = 0; k < instrument::ROLL_KINDS; ++k)
	{
		const auto kind = static_cast<RollKind>(k);
		auto one = std::make_unique<RollPill>(kind, ui::moduleColour(track));
		one->onClick = [this, kind] { RollChoice::take(ui, track, kind); };
		addAndMakeVisible(*one);
		pills.emplace_back(kind, std::move(one));
	}
}

bool RollOffer::isDue(const UiContext &ui, int track)
{
	const auto &data = ui.processor.getSequencerData();
	const auto &module = ui.modules.of(track);
	return !module.bodyOff() && !module.playsItself() && !data.choseRoll(data.shown(track));
}

int RollOffer::place(juce::Rectangle<int> room)
{
	const auto width = [this](bool named)
	{
		int all = -GAP;
		for (const auto &[kind, one] : pills)
			if (*RollChoice::refusal(ui, track, kind) == 0)
				all += GAP + one->widthFor(named);
		return all;
	};
	const bool named = width(true) <= room.getWidth();
	const int taken = juce::jmin(room.getWidth(), width(named));
	setBounds(room.withWidth(taken));
	auto row = getLocalBounds();
	for (const auto &[kind, one] : pills)
	{
		one->setVisible(*RollChoice::refusal(ui, track, kind) == 0); // the strings are those of a tanpura
		if (!one->isVisible())
			continue;
		one->setNamed(named);
		one->setBounds(row.removeFromLeft(one->widthFor(named)));
		row.removeFromLeft(GAP);
	}
	return taken;
}

RollPill *RollOffer::pill(RollKind wanted) const
{
	for (const auto &[kind, one] : pills)
		if (kind == wanted)
			return one.get();
	return nullptr;
}
