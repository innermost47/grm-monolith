// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/bodies/TarabBadge.h"
#include "core/modules/ParameterRegistry.h"
#include "core/strings/sympathetic/TarabTuning.h"
#include "core/tuning/Tuning.h"
#include "models/window/ui.hpp"
#include "widgets/pages/ModulePages.h"

using namespace instrument;

TarabBadge::TarabBadge(UiContext &context, int module) : ui(context), prefix(ParameterRegistry::modulePrefix(module)), watch(context.state)
{
	setName(prefix + "tarab");
	setTooltip("The sympathetic strings of this instrument. Click: their page, in Focus.");
	onClick = [this, module] { ModulePages::open(ui, module, FocusTopic::Tarab); };
	for (const char *id : {tarab::ENABLE_ID, tarab::RAGA_ID, tarab::TONIC_ID})
		watch.add(prefix + id);
	for (int i = 0; i < tarab::CAPACITY; ++i)
		watch.add(prefix + juce::String(TarabTuning::wireId(i)));
	ui.frames.add(this);
}

TarabBadge::~TarabBadge() { ui.frames.remove(this); }

int TarabBadge::read(const juce::String &suffix) const { return juce::roundToInt(ui.state.getRawParameterValue(prefix + suffix)->load()); }

juce::String TarabBadge::words() const
{
	if (read(tarab::ENABLE_ID) == 0)
		return "Tarab off";
	bool own = false;
	for (int i = 0; i < tarab::CAPACITY; ++i)
		own |= read(juce::String(TarabTuning::wireId(i))) != tarab::AUTOMATIC;
	return "Tarab: " + juce::String(tarab::RAGAS[read(tarab::RAGA_ID)]) + " in " + juce::String(Tuning::pitchClassName(read(tarab::TONIC_ID))) + (own ? ", retuned" : "");
}

void TarabBadge::paintButton(juce::Graphics &g, bool over, bool)
{
	g.setColour(juce::Colour(over ? ui::palette().warmWhite : ui::palette().mediumGrey));
	g.setFont(juce::FontOptions(ui::Typography{}.info));
	g.drawText(getButtonText(), getLocalBounds(), juce::Justification::centredLeft);
}

void TarabBadge::frame(double)
{
	if (watch.moved())
		setButtonText(words());
}
