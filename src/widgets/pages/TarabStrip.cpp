// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/pages/TarabStrip.h"
#include "core/gestures/KnobWriter.h"
#include "core/strings/sympathetic/TarabTuning.h"

using namespace instrument;

TarabStrip::TarabStrip(UiContext &context, int module, SitarKeySet &keys) : state(context.state), prefix(ParameterRegistry::modulePrefix(module))
{
	setName("The strings");
	for (int i = 0; i < tarab::CAPACITY; ++i)
	{
		wires.push_back(std::make_unique<TarabWire>(context, module, i));
		triggers.push_back(std::make_unique<SitarKeyMenu>(context, module, keys, sitar::ROW + i));
		triggers.back()->getPill().setTooltip("The key that plucks this string");
		addAndMakeVisible(*wires.back());
		addAndMakeVisible(*triggers.back());
	}
}

void TarabStrip::setRaga(int raga, int tonic)
{
	for (auto &wire : wires)
		wire->setRaga(raga, tonic);
}

void TarabStrip::refreshKeys()
{
	for (auto &trigger : triggers)
		trigger->refreshKey();
}

bool TarabStrip::isRetuned() const
{
	for (int i = 0; i < tarab::CAPACITY; ++i)
		if (state.getRawParameterValue(prefix + juce::String(TarabTuning::wireId(i)))->load() > tarab::AUTOMATIC + 0.5f)
			return true;
	return false;
}

int TarabStrip::sounding() const { return static_cast<int>(std::count_if(wires.begin(), wires.end(), [](const auto &wire) { return wire->pitch() >= 0; })); }

void TarabStrip::followRaga()
{
	const KnobWriter knobs(state, prefix);
	for (int i = 0; i < tarab::CAPACITY; ++i)
		knobs.set(juce::String(TarabTuning::wireId(i)), tarab::AUTOMATIC);
}

void TarabStrip::resized()
{
	constexpr int KEY = 26, GAP = 4;
	auto area = getLocalBounds();
	auto below = area.removeFromBottom(KEY);
	area.removeFromBottom(GAP);
	const int count = static_cast<int>(wires.size());
	for (int i = 0; i < count; ++i)
	{
		const int from = area.getWidth() * i / count, width = area.getWidth() * (i + 1) / count - from;
		wires[static_cast<std::size_t>(i)]->setBounds(area.getX() + from, area.getY(), width, area.getHeight());
		triggers[static_cast<std::size_t>(i)]->setBounds(below.getX() + from + 1, below.getY(), width - 2, KEY);
	}
}
