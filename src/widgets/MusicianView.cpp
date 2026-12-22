// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "MusicianView.h"
#include "../PluginProcessor.h"
#include "../core/ModuleInstrument.h"
#include "../core/ModulePower.hpp"
#include "../core/ParameterRegistry.h"
#include "../core/PlayerInstrument.h"
#include "../models/ExciterType.hpp"
#include "../models/ui.hpp"
#include "../style/CharacterSketch.h"

namespace
{
	constexpr double FRAME = 1.0 / 60.0;
	constexpr float FLOOR_DB = -48.0f, SETTLES = 7.0f; // 1/s
	constexpr float RESTING = 0.4f;					   // of the lungs, a chest at rest (estimate, for the drawing)
}

MusicianView::MusicianView(UiContext &context, int m) : ui(context), module(m)
{
	setName(juce::String(instrument::ParameterRegistry::modulePrefix(m)) + "musician");
	pose.colour = ui::moduleColour(m);
	setMouseCursor(juce::MouseCursor::PointingHandCursor);
	ui.frames.add(this);
}

MusicianView::~MusicianView() { ui.frames.remove(this); }

void MusicianView::frame(double elapsed)
{
	waited += elapsed;
	if (!isShowing() || waited < FRAME)
		return;
	const juce::String prefix(instrument::ParameterRegistry::modulePrefix(module));
	const auto choice = [&](const juce::String &suffix) { return juce::roundToInt(ui.state.getRawParameterValue(prefix + suffix)->load()); };
	auto now = pose;
	const int body = choice("geom"), exciter = choice("exciter");
	now.playing = instrument::power::soundingBody(static_cast<float>(choice(instrument::power::ID)), body) != 0;
	const auto suffix = instrument::ModuleInstrument::suffix(body, exciter, choice("keytrack") != 0);
	now.held = instrument::PlayerInstrument::of(body, exciter, suffix.empty() ? 0 : choice(juce::String(suffix)));
	now.sings = exciter == instrument::ExciterVoice;
	now.bows = exciter == instrument::ExciterBow;
	const auto breath = ui.processor.breath(module);
	const auto ease = static_cast<float>(1.0 - std::exp(-12.0 * waited));
	now.air += ((breath.present() ? breath.air : RESTING) - now.air) * ease;
	const float peak = juce::jmax(ui.processor.getModulePeakL(module), ui.processor.getModulePeakR(module));
	now.energy = juce::jmax(juce::jlimit(0.0f, 1.0f, 1.0f - juce::Decibels::gainToDecibels(peak, FLOOR_DB) / FLOOR_DB), now.energy * std::exp(-SETTLES * static_cast<float>(waited)));
	if (now.energy < 0.004f)
		now.energy = 0.0f;
	waited = 0.0;
	const bool changed = now.held != pose.held || now.playing != pose.playing || now.sings != pose.sings || std::abs(now.air - pose.air) > 0.002f || std::abs(now.energy - pose.energy) > 0.004f;
	if (!changed)
		return;
	pose = now;
	repaint();
}

void MusicianView::paint(juce::Graphics &g)
{
	CharacterSketch::paint(g, getLocalBounds().toFloat(), ui.view.look.characters[static_cast<std::size_t>(module)].load(), pose);
}

void MusicianView::mouseUp(const juce::MouseEvent &e)
{
	if (onClick && !e.mods.isPopupMenu() && e.mouseWasClicked())
		onClick();
}
