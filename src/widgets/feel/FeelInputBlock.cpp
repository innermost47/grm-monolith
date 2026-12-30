// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/feel/FeelInputBlock.h"
#include "PluginProcessor.h"
#include "core/modules/ParameterRegistry.h"
#include "models/window/ui.hpp"

namespace
{
	constexpr float ASLEEP = 0.45f; // opacity of an input that has no source: it can still be set
	struct Control
	{
		const char *id, *help;
	};
	constexpr Control EAR[] = {
		{instrument::feel::SENSITIVITY, "How loud Feel hears it, for a source that is too faint or too strong: its petal grows sooner or later. The direct sound stays the same."},
		{instrument::feel::THRESHOLD, "Peaks below this level are silent to Feel."},
		{instrument::feel::CURVE, "Above 1, light touches are softer. Below 1, they carry more weight."},
		{instrument::feel::TONE, "How much a darker or brighter sound changes the effort. At 0, only the level counts."},
		{instrument::feel::INFLUENCE_ID, "How much its playing moves those who follow: louder, softer, busier. Lower, they keep their calm; at 0 %, they only hear its rhythm; at 200 %, the least nuance carries them."}};
}

FeelInputBlock::FeelInputBlock(UiContext &context, int its) : ui(context), strip(its), ear(context, its)
{
	const juce::String prefix(instrument::ParameterRegistry::modulePrefix(instrument::place::FIRST_INPUT + strip));
	setName(prefix + "feel block");
	setInterceptsMouseClicks(false, true);
	for (std::size_t k = 0; k < knobs.size(); ++k)
	{
		knobs[k] = std::make_unique<ParamKnob>(ui, prefix + EAR[k].id, juce::Colour(ui::palette().gold));
		knobs[k]->setHelp(EAR[k].help);
		knobs[k]->keepValue();
		addAndMakeVisible(*knobs[k]);
	}
	knobs.back()->setText([](double value) { return juce::String(juce::roundToInt(100.0 * value)) + " %"; });
	frame(0.0);
	ui.frames.add(this);
}

FeelInputBlock::~FeelInputBlock() { ui.frames.remove(this); }

void FeelInputBlock::sit(const FeelSeat &where)
{
	const auto area = where.area(); // no larger: what moves beside it must not ask for it again
	setBounds(area);
	seat = where.from(area.getPosition());
	for (std::size_t k = 0; k < knobs.size(); ++k)
		knobs[k]->setBounds(seat.knobs[k]);
	repaint();
}

void FeelInputBlock::frame(double)
{
	const auto its = ui.processor.inputNames().label(instrument::place::FIRST_INPUT + strip);
	const bool on = ear.connected();
	const auto now = !on ? juce::String("no source") : "effort " + juce::String(juce::roundToInt(100.0f * ear.effort())) + " %";
	for (auto &knob : knobs)
		if (const float shown = on ? 1.0f : ASLEEP; knob->getAlpha() != shown)
			knob->setAlpha(shown);
	if (its == name && now == words)
		return;
	name = its;
	words = now;
	repaint(seat.name.getUnion(seat.status));
}

void FeelInputBlock::paint(juce::Graphics &g)
{
	if (!g.clipRegionIntersects(seat.written())) // the flower moves beside it at each refresh
		return;
	const ui::Typography type;
	const float shown = ear.connected() ? 1.0f : ASLEEP;
	g.setColour(juce::Colour(ui::palette().gold).withMultipliedAlpha(shown));
	g.setFont(juce::FontOptions(type.regular, juce::Font::bold));
	g.drawFittedText(name, seat.name.withTrimmedRight(seat.name.getWidth() * 2 / 5), juce::Justification::centredLeft, 1, 0.75f);
	g.setColour(juce::Colour(ui::palette().mediumGrey).withMultipliedAlpha(shown));
	g.setFont(juce::FontOptions(type.small));
	g.drawFittedText(words, seat.status.withTrimmedLeft(seat.status.getWidth() * 3 / 5), juce::Justification::centredRight, 1, 0.8f);
}
