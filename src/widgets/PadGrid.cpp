// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PadGrid.h"
#include <cmath>
#include "../PluginProcessor.h"
#include "../core/Tuning.h"
#include "../models/ui.hpp"

namespace
{
	constexpr float GAP = 6.0f, CORNER = 10.0f, HEAD = 0.34f, INSET = 6.0f; // the head: a share of the pad
	constexpr double STROKE_SECONDS = 0.3; // how long a stroke played by the view is held
	constexpr double GLOW_SECONDS = 0.22; // time constant of a struck pad's light
	constexpr float GLOW_OUT = 0.01f, TURNS_DARK = 0.55f, SOFTEST = 0.35f;
}

PadGrid::PadGrid(UiContext &context, int m) : ui(context), module(m), kit(context, m)
{
	setName("Pads");
	ui.frames.add(this);
}

PadGrid::~PadGrid()
{
	ui.frames.remove(this);
	letGo();
}

juce::Rectangle<float> PadGrid::padBounds(int pad) const
{
	const auto area = getLocalBounds().toFloat().expanded(0.5f * GAP);
	const float width = area.getWidth() / SIDE, height = area.getHeight() / SIDE;
	return juce::Rectangle<float>(area.getX() + static_cast<float>(pad % SIDE) * width, area.getBottom() - static_cast<float>(pad / SIDE + 1) * height, width, height).reduced(0.5f * GAP);
}

int PadGrid::padAt(juce::Point<float> position) const
{
	for (int pad = 0; pad < instrument::DRUM_PADS; ++pad)
		if (padBounds(pad).contains(position))
			return pad;
	return -1;
}

void PadGrid::choose(int pad)
{
	if (std::exchange(chosen, pad) != pad)
		repaint();
}

void PadGrid::strike(int pad, float velocity)
{
	letGo();
	held = DrumKit::keyOf(pad);
	lift = 0.0;
	ui.processor.screenKeys().play(held, velocity, module);
}

void PadGrid::letGo()
{
	if (const int key = std::exchange(held, -1); key >= 0)
		ui.processor.screenKeys().play(key, 0.0f, module);
}

void PadGrid::sound(int pad)
{
	if (!kit.plays())
		return;
	strike(pad, 0.5f * (SOFTEST + 1.0f));
	lift = STROKE_SECONDS;
}

void PadGrid::refresh(double elapsedSeconds)
{
	if (lift > 0.0 && (lift -= elapsedSeconds) <= 0.0)
		letGo();
	const auto fade = static_cast<float>(std::exp(-juce::jmax(0.0, elapsedSeconds) / GLOW_SECONDS));
	const unsigned struck = takeStrokes ? takeStrokes() : 0u;
	for (int pad = 0; pad < instrument::DRUM_PADS; ++pad)
	{
		auto &light = glow[static_cast<std::size_t>(pad)];
		const float before = light;
		light = (struck >> pad & 1u) != 0 ? 1.0f : light * fade < GLOW_OUT ? 0.0f : light * fade;
		if (light != before)
			repaint(padBounds(pad).getSmallestIntegerContainer());
	}
	if (const auto now = kit.signature(); std::exchange(drawn, now) != now)
		repaint();
}

void PadGrid::paintPad(juce::Graphics &g, int pad) const
{
	const auto &p = ui::palette();
	const ui::Typography type;
	const auto stroke = kit.stroke(pad);
	const bool used = kit.plays() && stroke.plays();
	const auto area = padBounds(pad);
	const float light = used ? glowOf(pad) : 0.0f;
	const auto colour = ui::moduleColour(module);
	g.setColour(juce::Colour(used ? p.charcoalLight : p.charcoalDark).interpolatedWith(colour, light));
	g.fillRoundedRectangle(area, CORNER);
	if (pad == chosen)
	{
		g.setColour(light > TURNS_DARK ? juce::Colour(p.warmWhite) : colour);
		g.drawRoundedRectangle(area.reduced(1.0f), CORNER, 2.0f);
	}
	auto text = area.reduced(INSET, 0.5f * INSET);
	const bool dark = light > TURNS_DARK;
	const float side = juce::jmin(area.getHeight() * HEAD, area.getWidth() * HEAD);
	auto foot = text.removeFromBottom(juce::jmax(side, 1.3f * type.small));
	g.setFont(juce::FontOptions(type.small));
	g.setColour(juce::Colour(dark ? p.obsidian : p.mediumGrey));
	g.drawText(juce::String(instrument::Tuning::noteName(DrumKit::keyOf(pad))), foot, juce::Justification::centredLeft, false);
	if (!used)
		return;
	g.setFont(juce::FontOptions(type.regular, juce::Font::bold));
	g.setColour(juce::Colour(dark ? p.obsidian : p.warmWhite));
	g.drawFittedText(kit.nameOf(pad), text.toNearestInt(), juce::Justification::centredLeft, 2, 0.8f);
	const auto head = foot.removeFromRight(side).withSizeKeepingCentre(side - 3.0f, side - 3.0f);
	const auto ink = dark ? juce::Colour(p.obsidian) : colour;
	g.setColour(ink.withAlpha(0.18f));
	g.fillEllipse(head);
	const float across = juce::jmax(3.0f, head.getWidth() * static_cast<float>(kit.landing(pad)));
	g.setColour(ink);
	g.drawEllipse(head.withSizeKeepingCentre(across, across), 1.8f);
}

void PadGrid::paint(juce::Graphics &g)
{
	for (int pad = 0; pad < instrument::DRUM_PADS; ++pad)
		if (g.clipRegionIntersects(padBounds(pad).getSmallestIntegerContainer()))
			paintPad(g, pad);
}

void PadGrid::mouseMove(const juce::MouseEvent &e)
{
	const int pad = padAt(e.position);
	const auto stroke = pad >= 0 ? kit.stroke(pad) : instrument::DrumStroke{};
	setTooltip(pad >= 0 && kit.plays() && stroke.plays() ? kit.nameOf(pad) + ", " + instrument::Tuning::noteName(DrumKit::keyOf(pad)) + ". A double-click on its name, or a right-click, calls it otherwise." : juce::String());
}

void PadGrid::mouseDown(const juce::MouseEvent &e)
{
	const int pad = padAt(e.position);
	if (pad < 0 || !kit.plays())
		return;
	choose(pad);
	if (e.mods.isPopupMenu())
		return rename(pad);
	const auto area = padBounds(pad);
	if (isHeard())
		strike(pad, juce::jmap((e.position.y - area.getY()) / area.getHeight(), SOFTEST, 1.0f));
	if (onPress)
		onPress(pad);
}

void PadGrid::mouseUp(const juce::MouseEvent &) { letGo(); }

juce::Rectangle<float> PadGrid::nameBounds(int pad) const { return padBounds(pad).withTrimmedBottom(padBounds(pad).getHeight() * 0.45f).reduced(0.5f * INSET); }

void PadGrid::mouseDoubleClick(const juce::MouseEvent &e)
{
	if (const int pad = padAt(e.position); pad >= 0 && kit.plays() && nameBounds(pad).contains(e.position))
		rename(pad);
}

void PadGrid::rename(int pad)
{
	if (!kit.stroke(pad).plays())
		return;
	letGo();
	naming = std::make_unique<juce::TextEditor>("Pad name");
	naming->setInputRestrictions(instrument::InstrumentNames::LONGEST_PAD);
	naming->setFont(juce::FontOptions(ui::Typography{}.regular, juce::Font::bold));
	naming->setText(kit.nameOf(pad), false);
	naming->setTooltip("Left empty, the stroke takes its own name back");
	naming->setBounds(nameBounds(pad).toNearestInt());
	naming->onReturnKey = [this, pad] { endNaming(pad, true); };
	naming->onFocusLost = [this, pad] { endNaming(pad, true); };
	naming->onEscapeKey = [this, pad] { endNaming(pad, false); };
	addAndMakeVisible(*naming);
	naming->selectAll();
	naming->grabKeyboardFocus();
}

void PadGrid::endNaming(int pad, bool kept)
{
	if (naming == nullptr || !naming->isVisible())
		return;
	naming->setVisible(false); // it goes with the next one: this is called by itself
	const auto text = naming->getText().trim();
	if (kept && text != kit.nameOf(pad))
		ui.processor.edits().changeSound([&] { ui.processor.nameStroke(module, pad, {text, kit.strokeId(pad)}); });
	repaint();
}
