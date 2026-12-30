// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/modules/ModulePetal.h"
#include "PluginProcessor.h"
#include "models/window/ui.hpp"

namespace
{
	constexpr float LEADS = 0.62f; // how solid the matter of who leads is
	constexpr float HEARD = 0.03f; // of presence, or of what sounds
}

ModulePetal::ModulePetal(UiContext &context, int its) : FeelPetal(context, ui::moduleColour(its)), module(its), feel(context.state, context.processor.getSequencerData()) {}

bool ModulePetal::recut()
{
	const auto now = ui.light.solves();
	if (now == solved)
		return false;
	solved = now;
	if (ui.light[module].resting == cut)
		return false;
	cut = ui.light[module].resting;
	figure = instrument::light::PetalFigure(cut);
	return true;
}

FeelAnswer ModulePetal::answer()
{
	using instrument::light::PetalCurve;
	FeelAnswer says;
	const auto now = feel.latest();
	const auto m = static_cast<std::size_t>(module);
	const float sounds = played();
	if (feel.follows(module))
	{
		says.outline = PetalCurve::carried(feel.range(module));
		says.awake = true;
		if (now)
		{
			says.place = now->energy[m];
			says.stored = now->reserve[m];
			says.presence = 1.0f;
		}
		return says;
	}
	says.outline = PetalCurve::carried({});
	says.body = LEADS;
	const bool told = now && now->presence[m] > HEARD;
	says.place = told ? now->push[m] : sounds;
	says.presence = told ? juce::jmax(now->presence[m], juce::jmin(1.0f, 2.0f * sounds)) : sounds > HEARD ? 1.0f : 0.0f;
	says.awake = says.presence > HEARD;
	return says;
}

bool ModulePetal::sound(double elapsed) { return figure.sound(ui.light[module].level, elapsed); }

float ModulePetal::played() const { return instrument::light::PetalCurve::placeOf(juce::jmax(ui.processor.getModulePeakL(module), ui.processor.getModulePeakR(module))); }

float ModulePetal::struckNow() const { return played(); }

bool ModulePetal::strikes(double elapsed)
{
	const double age = ui.light[module].ages.front();
	return age >= 0.0 && age < juce::jmax(elapsed, 1.0e-9); // told as 0 on the refresh it is heard, older by a refresh on the next
}
